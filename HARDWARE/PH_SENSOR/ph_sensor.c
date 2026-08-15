/**
 * @file ph_sensor.c
 * @brief 一体式工业PH变送器 (SN-*-PH-N01-*) 驱动实现
 *        基于 STM_DOOR 工程 HARDWARE/RS485/rs485.c 的 Modbus RTU 驱动架构
 *
 * 协议细节:
 *   - 通讯参数: 默认4800bps, 8N1
 *   - 功能码03: 读保持寄存器 (PH值, 温度)
 *   - 功能码06: 写单个寄存器 (偏差值, 地址, 波特率)
 *   - 功能码10: 写多个寄存器 (电极标定)
 *   - CRC16: Modbus标准多项式 0x8005, 初始值 0xFFFF
 *
 * 参考: 一体式工业PH变送器485型说明书 第4章
 */
#include "ph_sensor.h"
#include "delay.h"

/*
 * ==================== 全局变量 ====================
 */
static volatile uint8_t  PH_RX_BUF[PH_RX_BUF_SIZE];  /* 中断接收缓冲区 */
static volatile uint16_t PH_RX_CNT = 0;               /* 当前已接收字节数 */
static volatile uint8_t  PH_RX_COMPLETE = 0;          /* 一帧接收完成标志 (IDLE中断置位) */

/* 传感器全局状态 */
ph_sensor_t g_ph_sensor = {
    .ph_value       = 0.0f,
    .temperature    = 0.0f,
    .ph_offset      = 0.0f,
    .temp_offset    = 0.0f,
    .slave_addr     = PH_DEFAULT_ADDR,
    .baudrate       = PH_DEFAULT_BAUDRATE,
    .connected      = 0,
    .last_read_tick = 0,
    .error_count    = 0,
};

/*
 * ==================== 内部函数声明 ====================
 */
static uint16_t PH_CRC16(uint8_t *buf, uint16_t len);
static int8_t   PH_SendAndReceive(uint8_t *sendBuf, uint16_t sendLen,
                                   uint8_t *recvBuf, uint16_t *recvLen,
                                   uint8_t expectedFC);

/*
 * ==================== PH传感器初始化 ====================
 * 功能: 配置USART1 (PA9=TX, PA10=RX) + PA8方向控制引脚
 * 参数: baudrate - 波特率, slaveAddr - 从站地址
 * 流程: GPIO时钟 → 引脚模式 → USART参数 → 中断 → 使能
 * 硬件: MCU ↔ SP3485EN(RS485收发器) ↔ PH传感器 (原理图: 485_DIR→PA8)
 */
void PH_Init(uint32_t baudrate, uint8_t slaveAddr)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 1. 保存配置 */
    g_ph_sensor.slave_addr = slaveAddr;
    g_ph_sensor.baudrate   = baudrate;

    /* 2. 使能相关时钟 (USART1在APB2总线, 与USART2/3的APB1不同) */
    RCC_APB2PeriphClockCmd(PH_USART_GPIO_CLK | PH_DIR_CLK | PH_USART_CLK | RCC_APB2Periph_AFIO, ENABLE);

    /* 3. 配置RS485方向控制引脚 PA8 (推挽输出, 默认接收模式) */
    GPIO_InitStructure.GPIO_Pin = PH_DIR_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(PH_DIR_PORT, &GPIO_InitStructure);
    PH_RX_ENABLE();  /* 初始化为接收模式 (PA8=0) */

    /* 4. 配置USART1发送引脚 PA9 (复用推挽输出) */
    GPIO_InitStructure.GPIO_Pin = PH_USART_TX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(PH_USART_TX_PORT, &GPIO_InitStructure);

    /* 5. 配置USART1接收引脚 PA10 (浮空输入) */
    GPIO_InitStructure.GPIO_Pin = PH_USART_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(PH_USART_RX_PORT, &GPIO_InitStructure);

    /* 复位USART1 (清除之前的配置状态, USART1在APB2总线) */
    RCC_APB2PeriphResetCmd(PH_USART_CLK, ENABLE);
    RCC_APB2PeriphResetCmd(PH_USART_CLK, DISABLE);

    /* 6. USART基本参数 */
    USART_InitStructure.USART_BaudRate = baudrate;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;     /* 8位数据 */
    USART_InitStructure.USART_StopBits = USART_StopBits_1;          /* 1位停止 */
    USART_InitStructure.USART_Parity = USART_Parity_No;              /* 无校验 */
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx; /* 双工 */
    USART_Init(PH_USART, &USART_InitStructure);

    /* 7. 配置USART1中断优先级 */
    NVIC_InitStructure.NVIC_IRQChannel = PH_USART_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* 8. 开启接收中断(RXNE)和空闲中断(IDLE)
     *    RXNE: 每收到一个字节触发, 存入缓冲区
     *    IDLE: 总线空闲时触发, 表示一帧数据接收完毕 */
    USART_ITConfig(PH_USART, USART_IT_RXNE, ENABLE);
    USART_ITConfig(PH_USART, USART_IT_IDLE, ENABLE);

    /* 9. 使能USART1 */
    USART_Cmd(PH_USART, ENABLE);

    /* 10. 清空接收缓冲区 */
    PH_ClearRxBuffer();
}

/*
 * ==================== USART1 中断服务函数 ====================
 * 触发条件:
 *   1. RXNE — 收到一个字节 → 存入缓冲区
 *   2. IDLE — 总线空闲 → 标记接收完成
 *
 * 数据帧结构 (Modbus RTU):
 *   [地址1byte] [功能码1byte] [数据Nbyte] [CRC16_2byte]
 *   帧之间由IDLE中断检测空闲来标记一帧接收完毕
 */
void PH_USART_IRQHandler(void)
{
    uint8_t res;

    if (USART_GetITStatus(PH_USART, USART_IT_RXNE) != RESET)
    {
        res = USART_ReceiveData(PH_USART);

        if (PH_RX_CNT < PH_RX_BUF_SIZE)
        {
            PH_RX_BUF[PH_RX_CNT++] = res;
        }
        else
        {
            /* 溢出保护: 重置缓冲区 */
            PH_RX_CNT = 0;
            PH_RX_COMPLETE = 0;
        }
    }

    if (USART_GetITStatus(PH_USART, USART_IT_IDLE) != RESET)
    {
        /* 读DR清除IDLE标志 (必须读DR才能清除) */
        USART_ReceiveData(PH_USART);
        PH_RX_COMPLETE = 1;
    }
}

/*
 * ==================== CRC16 计算 (Modbus RTU) ====================
 * 参数: buf - 数据指针, len - 长度
 * 返回值: 16位CRC校验值
 * 算法: CRC-16/Modbus (多项式 0x8005, 初始值 0xFFFF)
 *       先发低字节(Lo) → 后发高字节(Hi)
 */
static uint16_t PH_CRC16(uint8_t *buf, uint16_t len)
{
    uint16_t crc = 0xFFFF;
    uint8_t i;

    while (len--)
    {
        crc ^= *buf++;
        for (i = 0; i < 8; i++)
        {
            if (crc & 0x0001)
                crc = (crc >> 1) ^ 0xA001;  /* 多项式0x8005 (反转后0xA001) */
            else
                crc >>= 1;
        }
    }
    return crc;
}

/*
 * ==================== 发送数据 ====================
 * 功能: 切换为发送模式 → 发送len字节 → 切回接收模式
 */
static void PH_SendData(uint8_t *data, uint16_t len)
{
    uint16_t i;

    PH_TX_ENABLE();         /* PD7=1 → 发送模式 */
    delay_us(50);            /* 等待收发器切换稳定 (~50μs) */

    for (i = 0; i < len; i++)
    {
        USART_SendData(PH_USART, data[i]);
        while (USART_GetFlagStatus(PH_USART, USART_FLAG_TXE) == RESET);
    }

    /* 等待最后一字节发送完成 */
    while (USART_GetFlagStatus(PH_USART, USART_FLAG_TC) == RESET);

    delay_us(100);           /* 等待最后一个bit发出 */
    PH_RX_ENABLE();          /* PD7=0 → 接收模式 */
}

/*
 * ==================== 清空接收缓冲区 ====================
 */
void PH_ClearRxBuffer(void)
{
    PH_RX_CNT = 0;
    PH_RX_COMPLETE = 0;
}

/*
 * ==================== 发送请求并接收响应 ====================
 * 功能: 发送Modbus请求帧 → 等待响应 → 校验CRC → 返回
 * 参数:
 *   sendBuf    - 待发送的帧数据 (含CRC)
 *   sendLen    - 发送帧长度
 *   recvBuf    - 接收缓冲区 (输出)
 *   recvLen    - 接收长度 (输出)
 *   expectedFC - 期望的功能码
 * 返回值: 0=成功, -1=超时, -2=CRC错误, -3=地址错误, -4=功能码异常
 */
static int8_t PH_SendAndReceive(uint8_t *sendBuf, uint16_t sendLen,
                                 uint8_t *recvBuf, uint16_t *recvLen,
                                 uint8_t expectedFC)
{
    uint16_t i;
    uint16_t crcCalc, crcRecv;
    uint16_t timeout;

    /* 1. 清空接收缓冲区, 准备接收新数据 */
    PH_ClearRxBuffer();

    /* 2. 发送请求 */
    PH_SendData(sendBuf, sendLen);

    /* 3. 等待响应 (带超时) */
    timeout = PH_RESPONSE_TIMEOUT_MS;
    while (timeout--)
    {
        if (PH_RX_COMPLETE)
            break;
        delay_ms(1);
    }

    /* 4. 检查超时 */
    if (!PH_RX_COMPLETE)
    {
        g_ph_sensor.error_count++;
        return -1;  /* 超时 */
    }

    /* 5. 拷贝接收数据 */
    *recvLen = PH_RX_CNT;
    for (i = 0; i < PH_RX_CNT; i++)
    {
        recvBuf[i] = PH_RX_BUF[i];
    }

    /* 6. 最小帧长度检查 */
    if (*recvLen < 5)
    {
        g_ph_sensor.error_count++;
        return -1;  /* 数据过短 */
    }

    /* 7. 地址检查 */
    if (recvBuf[0] != g_ph_sensor.slave_addr)
    {
        g_ph_sensor.error_count++;
        return -3;  /* 地址错误 */
    }

    /* 8. 异常响应检查 (功能码最高位置1表示异常) */
    if (recvBuf[1] == (expectedFC | 0x80))
    {
        g_ph_sensor.error_count++;
        return -4;  /* 功能码异常 (传感器返回异常码) */
    }

    /* 9. 功能码检查 */
    if (recvBuf[1] != expectedFC)
    {
        g_ph_sensor.error_count++;
        return -4;  /* 功能码不匹配 */
    }

    /* 10. CRC校验 */
    crcCalc = PH_CRC16(recvBuf, *recvLen - 2);
    crcRecv = recvBuf[*recvLen - 2] | (recvBuf[*recvLen - 1] << 8);
    if (crcCalc != crcRecv)
    {
        g_ph_sensor.error_count++;
        return -2;  /* CRC错误 */
    }

    /* 成功 */
    g_ph_sensor.error_count = 0;
    g_ph_sensor.connected = 1;
    g_ph_sensor.last_read_tick = 0;  /* 调用者负责记录tick */
    return 0;
}

/*
 * ==================== 读取PH值和温度 (FC03) ====================
 * 功能: 一次读取2个保持寄存器 (PH_REG_PH_VALUE 和 PH_REG_TEMP_VALUE)
 * 返回值: 0=成功, 负数=失败
 */
int8_t PH_ReadValues(void)
{
    uint8_t sendBuf[8];
    uint16_t crc;
    uint16_t recvLen;
    uint8_t recvBuf[PH_RX_BUF_SIZE];
    uint16_t rawPH, rawTemp;
    int8_t ret;

    /* ---- 构建请求帧: 读保持寄存器 (FC03) ---- */
    sendBuf[0] = g_ph_sensor.slave_addr;
    sendBuf[1] = PH_FC_READ_HOLDING_REG;             /* 功能码 0x03 */
    sendBuf[2] = (PH_REG_PH_VALUE >> 8) & 0xFF;      /* 起始地址高字节 */
    sendBuf[3] = PH_REG_PH_VALUE & 0xFF;              /* 起始地址低字节 */
    sendBuf[4] = 0x00;                                /* 寄存器数量高字节 (2个) */
    sendBuf[5] = 0x02;                                /* 寄存器数量低字节 */

    crc = PH_CRC16(sendBuf, 6);
    sendBuf[6] = crc & 0xFF;                          /* CRC低字节 */
    sendBuf[7] = (crc >> 8) & 0xFF;                  /* CRC高字节 */

    /* ---- 发送并接收 ---- */
    ret = PH_SendAndReceive(sendBuf, 8, recvBuf, &recvLen, PH_FC_READ_HOLDING_REG);
    if (ret != 0)
        return ret;

    /* ---- 解析响应数据 (大端: 高字节在前) ---- */
    /* recvBuf[0]=地址, [1]=功能码, [2]=有效字节数(4), [3-4]=PH值, [5-6]=温度, [7-8]=CRC */
    if (recvBuf[2] != 4)  /* 4字节 = 2个寄存器 × 2字节 */
        return -5;         /* 数据长度错误 */

    /* 提取PH值 (16位无符号, 实际值×100) */
    rawPH = (recvBuf[3] << 8) | recvBuf[4];
    g_ph_sensor.ph_value = (float)rawPH / 100.0f;

    /* 提取温度 (16位有符号, 实际值×10) */
    rawTemp = (recvBuf[5] << 8) | recvBuf[6];
    g_ph_sensor.temperature = (float)((int16_t)rawTemp) / 10.0f;

    g_ph_sensor.error_count = 0;
    return 0;
}

/*
 * ==================== 仅读取PH值 (FC03) ====================
 */
int8_t PH_ReadPHValue(float *phVal)
{
    int8_t ret = PH_ReadValues();
    if (ret == 0 && phVal)
    {
        *phVal = g_ph_sensor.ph_value;
    }
    return ret;
}

/*
 * ==================== 仅读取温度 (FC03) ====================
 */
int8_t PH_ReadTemperature(float *tempVal)
{
    int8_t ret = PH_ReadValues();
    if (ret == 0 && tempVal)
    {
        *tempVal = g_ph_sensor.temperature;
    }
    return ret;
}

/*
 * ==================== 写单个寄存器 (FC06) ====================
 * 功能: 通用Modbus写单个寄存器
 * 参数: regAddr - 寄存器地址, value - 要写入的16位值
 * 返回值: 0=成功, 负数=失败
 */
static int8_t PH_WriteSingleRegister(uint16_t regAddr, uint16_t value)
{
    uint8_t sendBuf[8];
    uint16_t crc;
    uint16_t recvLen;
    uint8_t recvBuf[PH_RX_BUF_SIZE];
    int8_t ret;

    /* 构建请求帧 */
    sendBuf[0] = g_ph_sensor.slave_addr;
    sendBuf[1] = PH_FC_WRITE_SINGLE_REG;       /* 功能码 0x06 */
    sendBuf[2] = (regAddr >> 8) & 0xFF;         /* 寄存器地址高字节 */
    sendBuf[3] = regAddr & 0xFF;                /* 寄存器地址低字节 */
    sendBuf[4] = (value >> 8) & 0xFF;           /* 数据高字节 */
    sendBuf[5] = value & 0xFF;                  /* 数据低字节 */

    crc = PH_CRC16(sendBuf, 6);
    sendBuf[6] = crc & 0xFF;
    sendBuf[7] = (crc >> 8) & 0xFF;

    /* 发送并等待响应 (写入后等待传感器应答确认) */
    ret = PH_SendAndReceive(sendBuf, 8, recvBuf, &recvLen, PH_FC_WRITE_SINGLE_REG);
    return ret;
}

/*
 * ==================== 设置PH偏差值 (FC06) ====================
 */
int8_t PH_SetPHOffset(float offset)
{
    int16_t rawOffset;
    int8_t ret;

    /* PH偏差值: 实际值×100, 如0.10 → 10 */
    rawOffset = (int16_t)(offset * 100.0f);

    ret = PH_WriteSingleRegister(PH_REG_PH_OFFSET, (uint16_t)rawOffset);
    if (ret == 0)
    {
        g_ph_sensor.ph_offset = offset;
    }
    return ret;
}

/*
 * ==================== 设置温度偏差值 (FC06) ====================
 */
int8_t PH_SetTempOffset(float offset)
{
    int16_t rawOffset;
    int8_t ret;

    /* 温度偏差值: 实际值×10, 如0.5 → 5 */
    rawOffset = (int16_t)(offset * 10.0f);

    ret = PH_WriteSingleRegister(PH_REG_TEMP_OFFSET, (uint16_t)rawOffset);
    if (ret == 0)
    {
        g_ph_sensor.temp_offset = offset;
    }
    return ret;
}

/*
 * ==================== 写多个寄存器 (FC10) ====================
 * 功能: 用于电极标定 (向 0x0120 和 0x0121 写入标定参数)
 * 参数: regAddr - 起始寄存器地址, values - 待写入的寄存器值数组, regNum - 寄存器数量
 * 返回值: 0=成功, 负数=失败
 */
static int8_t PH_WriteMultipleRegisters(uint16_t regAddr, uint16_t *values, uint16_t regNum)
{
    uint8_t sendBuf[256];
    uint16_t crc;
    uint16_t recvLen;
    uint8_t recvBuf[PH_RX_BUF_SIZE];
    uint8_t byteCount = regNum * 2;
    uint16_t i;
    int8_t ret;

    if (regNum == 0 || byteCount > 240)
        return -6;  /* 参数错误 */

    /* 构建请求帧 */
    sendBuf[0] = g_ph_sensor.slave_addr;
    sendBuf[1] = PH_FC_WRITE_MULTIPLE_REG;       /* 功能码 0x10 */
    sendBuf[2] = (regAddr >> 8) & 0xFF;           /* 起始地址高 */
    sendBuf[3] = regAddr & 0xFF;                  /* 起始地址低 */
    sendBuf[4] = (regNum >> 8) & 0xFF;            /* 寄存器数高 */
    sendBuf[5] = regNum & 0xFF;                   /* 寄存器数低 */
    sendBuf[6] = byteCount;                       /* 数据字节数 */

    /* 填充寄存器值 (大端) */
    for (i = 0; i < regNum; i++)
    {
        sendBuf[7 + i * 2]     = (values[i] >> 8) & 0xFF;
        sendBuf[8 + i * 2]     = values[i] & 0xFF;
    }

    crc = PH_CRC16(sendBuf, 7 + byteCount);
    sendBuf[7 + byteCount]     = crc & 0xFF;
    sendBuf[8 + byteCount]     = (crc >> 8) & 0xFF;

    /* 发送并等待响应 */
    ret = PH_SendAndReceive(sendBuf, 9 + byteCount, recvBuf, &recvLen,
                             PH_FC_WRITE_MULTIPLE_REG);
    return ret;
}

/*
 * ==================== 电极标定第一点 (FC10) ====================
 * 说明: 向 0x0120 写 0x0001, 向 0x0121 写 标准PH值×100
 */
int8_t PH_CalibratePoint1(float standardPH)
{
    uint16_t values[2];
    uint16_t phRaw;

    phRaw = (uint16_t)(standardPH * 100.0f);
    values[0] = 0x0001;       /* 标定点标识: 第一点 */
    values[1] = phRaw;        /* 标准PH值×100 */

    return PH_WriteMultipleRegisters(PH_REG_CALIB_POINT, values, 2);
}

/*
 * ==================== 电极标定第二点 (FC10) ====================
 * 说明: 向 0x0120 写 0x0002, 向 0x0121 写 标准PH值×100
 */
int8_t PH_CalibratePoint2(float standardPH)
{
    uint16_t values[2];
    uint16_t phRaw;

    phRaw = (uint16_t)(standardPH * 100.0f);
    values[0] = 0x0002;       /* 标定点标识: 第二点 */
    values[1] = phRaw;        /* 标准PH值×100 */

    return PH_WriteMultipleRegisters(PH_REG_CALIB_POINT, values, 2);
}

/*
 * ==================== 修改设备地址 (FC06) ====================
 */
int8_t PH_SetAddress(uint8_t newAddr)
{
    if (newAddr < 1 || newAddr > 254)
        return -6;  /* 地址范围错误 */

    return PH_WriteSingleRegister(PH_REG_DEVICE_ADDR, (uint16_t)newAddr);
}

/*
 * ==================== 修改波特率 (FC06) ====================
 */
int8_t PH_SetBaudrate(uint8_t baudIdx)
{
    if (baudIdx > 7)
        return -6;  /* 参数错误 */

    return PH_WriteSingleRegister(PH_REG_BAUDRATE, (uint16_t)baudIdx);
}

/*
 * ==================== 获取传感器状态指针 ====================
 */
ph_sensor_t* PH_GetSensor(void)
{
    return &g_ph_sensor;
}
