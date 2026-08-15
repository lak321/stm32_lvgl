/**
 * @file ph_sensor.h
 * @brief 一体式工业PH变送器 (SN-*-PH-N01-*) 驱动
 *        通讯协议: ModBus-RTU (RS485)
 *        默认参数: 地址=0x01, 波特率=4800bps, 8N1
 *
 * 硬件连接 (根据原理图 SCH_Schematic1_2026-07-26):
 *   MCU       SP3485EN     PH传感器
 *   ─────────────────────────────────────
 *   PA9   →   DI          USART1_TX, 发送数据
 *   PA10  →   RO          USART1_RX, 接收数据
 *   PA8   →   RE/DE       方向控制: 高=发送, 低=接收
 *
 * 注: PC 模拟器工程 (pc_simulator/) 为独立原型, 引脚不同
 *     本文件为嵌入式目标 (stm32_lvgl/) 实际硬件驱动
 *
 * 参考: STM_DOOR 工程 HARDWARE/RS485/rs485.c 的 Modbus RTU 架构
 */
#ifndef __PH_SENSOR_H
#define __PH_SENSOR_H

#include "stm32f10x.h"
#include <stdio.h>

/*
 * ======================================================================
 * 硬件引脚定义 (根据原理图)
 *   RS485:  USART1  →  SP3485EN 收发器
 *   485_DIR → PA8   方向控制
 *   485_TX  → PA9   USART1_TX
 *   485_RX  → PA10  USART1_RX
 * ======================================================================
 */

/* USART1: 用于与 SP3485EN (RS485) 通讯 */
#define PH_USART                    USART1
#define PH_USART_IRQn               USART1_IRQn
#define PH_USART_IRQHandler         USART1_IRQHandler
#define PH_USART_CLK                RCC_APB2Periph_USART1
#define PH_USART_GPIO_CLK           RCC_APB2Periph_GPIOA
#define PH_USART_TX_PIN             GPIO_Pin_9
#define PH_USART_TX_PORT            GPIOA
#define PH_USART_RX_PIN             GPIO_Pin_10
#define PH_USART_RX_PORT            GPIOA

/* RS485 方向控制 (PA8) 根据原理图: 485_DIR → PA8 */
#define PH_DIR_PORT                 GPIOA
#define PH_DIR_PIN                  GPIO_Pin_8
#define PH_DIR_CLK                  RCC_APB2Periph_GPIOA

#define PH_TX_ENABLE()              GPIO_SetBits(PH_DIR_PORT, PH_DIR_PIN)   /* PA8=1, 发送模式 */
#define PH_RX_ENABLE()              GPIO_ResetBits(PH_DIR_PORT, PH_DIR_PIN) /* PA8=0, 接收模式 */

/*
 * ======================================================================
 * Modbus 功能码
 * ======================================================================
 */
#define PH_FC_READ_HOLDING_REG      0x03    /* 读保持寄存器 */
#define PH_FC_WRITE_SINGLE_REG      0x06    /* 写单个寄存器 */
#define PH_FC_WRITE_MULTIPLE_REG    0x10    /* 写多个寄存器 */

/*
 * ======================================================================
 * PH传感器寄存器地址 (ModBus-RTU)
 * 说明: 位号参照说明书第4章 4.3节
 * ======================================================================
 */
#define PH_REG_PH_VALUE             0x0000  /* PH值 (16位无符号, 实际值×100)        */
#define PH_REG_TEMP_VALUE           0x0001  /* 温度 (16位有符号, 实际值×10)         */
#define PH_REG_PH_OFFSET            0x0050  /* PH偏差值 (16位有符号, 实际值×100)    */
#define PH_REG_TEMP_OFFSET          0x0051  /* 温度偏差值 (16位有符号, 实际值×10)   */
#define PH_REG_MANUAL_COMP          0x0060  /* 是否手动补偿 (1=是, 0=否)            */
#define PH_REG_MANUAL_TEMP          0x0061  /* 手动补偿温度 (16位有符号, 实际值×10) */
#define PH_REG_CALIB_POINT          0x0120  /* 电极标定点 (第1点=0x0001, 第2点=0x0002) */
#define PH_REG_CALIB_VALUE          0x0121  /* 标定点标准PH值×100                   */
#define PH_REG_DEVICE_ADDR          0x07D0  /* 设备地址 1~254 (默认1)               */
#define PH_REG_BAUDRATE             0x07D1  /* 波特率设置                           */

/* 波特率值定义 (写 PH_REG_BAUDRATE) */
#define PH_Baud_2400     0
#define PH_Baud_4800     1
#define PH_Baud_9600     2
#define PH_Baud_19200    3
#define PH_Baud_38400    4
#define PH_Baud_57600    5
#define PH_Baud_115200   6
#define PH_Baud_1200     7

/*
 * ======================================================================
 * 默认配置
 * ======================================================================
 */
#define PH_DEFAULT_ADDR             0x01    /* 默认从站地址 */
#define PH_DEFAULT_BAUDRATE         4800    /* PH传感器默认波特率 */

/* 缓冲区大小 */
#define PH_RX_BUF_SIZE              32      /* 接收缓冲区 (字节) */
#define PH_TX_BUF_SIZE              32      /* 发送缓冲区 (字节) */

/* 超时等待时间 */
#define PH_RESPONSE_TIMEOUT_MS      200     /* 等待传感器响应超时 (ms) */

/*
 * ======================================================================
 * PH传感器状态结构体
 * ======================================================================
 */
typedef struct {
    float       ph_value;           /* PH值 (0.00~14.00) */
    float       temperature;        /* 温度 (0~60℃) */
    float       ph_offset;          /* PH偏差值 */
    float       temp_offset;        /* 温度偏差值 */
    uint8_t     slave_addr;         /* 从站地址 */
    uint32_t    baudrate;           /* 当前波特率 */
    uint8_t     connected;          /* 通讯正常标志: 1=已连接, 0=未连接 */
    uint32_t    last_read_tick;     /* 上次成功读取的时间戳 */
    uint8_t     error_count;        /* 连续错误计数 */
} ph_sensor_t;

/*
 * ======================================================================
 * 外部全局变量
 * ======================================================================
 */
extern ph_sensor_t g_ph_sensor;     /* PH传感器全局状态 */

/*
 * ======================================================================
 * 函数声明
 * ======================================================================
 */

/**
 * @brief 初始化PH传感器485 (USART1 + PA8方向控制)
 * @param baudrate 波特率 (默认4800)
 * @param slaveAddr 从站地址 (默认0x01)
 */
void PH_Init(uint32_t baudrate, uint8_t slaveAddr);

/**
 * @brief 读取PH值和温度 (FC03, 连续读2个寄存器)
 * @retval 0=成功, -1=超时, -2=校验错误, -3=地址错误, -4=功能码异常
 */
int8_t PH_ReadValues(void);

/**
 * @brief 仅读取PH值 (FC03)
 * @param[out] phVal 读取到的PH值
 * @retval 0=成功, 负数=失败
 */
int8_t PH_ReadPHValue(float *phVal);

/**
 * @brief 仅读取温度 (FC03)
 * @param[out] tempVal 读取到的温度值(℃)
 * @retval 0=成功, 负数=失败
 */
int8_t PH_ReadTemperature(float *tempVal);

/**
 * @brief 设置PH偏差值 (FC06)
 * @param offset 偏差值 (如0.10表示+0.10PH)
 * @retval 0=成功, 负数=失败
 */
int8_t PH_SetPHOffset(float offset);

/**
 * @brief 设置温度偏差值 (FC06)
 * @param offset 偏差值 (如0.5表示+0.5℃)
 * @retval 0=成功, 负数=失败
 */
int8_t PH_SetTempOffset(float offset);

/**
 * @brief 电极标定第一点 (FC10)
 * @param standardPH 标准PH溶液值 (如4.01)
 * @retval 0=成功, 负数=失败
 */
int8_t PH_CalibratePoint1(float standardPH);

/**
 * @brief 电极标定第二点 (FC10)
 * @param standardPH 标准PH溶液值 (如9.18)
 * @retval 0=成功, 负数=失败
 */
int8_t PH_CalibratePoint2(float standardPH);

/**
 * @brief 修改设备地址 (FC06)
 * @param newAddr 新地址 (1~254)
 * @retval 0=成功, 负数=失败
 */
int8_t PH_SetAddress(uint8_t newAddr);

/**
 * @brief 修改波特率 (FC06)
 * @param baudIdx 波特率索引 (PH_Baud_xxx)
 * @retval 0=成功, 负数=失败
 */
int8_t PH_SetBaudrate(uint8_t baudIdx);

/**
 * @brief 清空接收缓冲区
 */
void PH_ClearRxBuffer(void);

/**
 * @brief 获取传感器状态指针
 */
ph_sensor_t* PH_GetSensor(void);

#endif /* __PH_SENSOR_H */
