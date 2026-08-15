================================================================================
  1.8寸LCD显示屏 - STM32F103ZET6 硬件SPI+DMA
  MCU: STM32F103ZE (Cortex-M3)
  LCD: ST7735S 1.8寸 (128x160)
  触摸: XPT2046
  工具链: GCC + KEIL 双编译
================================================================================

  作者: HuangKai (野火电子)
  版本: V2.0
  日期: 2018-10-31
  GitHub参考: https://github.com/lak321/-STM32-plc- (STM_DOOR门禁控制器)

================================================================================

1. 项目说明
   STM32F103ZET6 驱动 1.8寸LCD显示屏 (ST7735S)，使用硬件SPI1 + DMA1 进行高速
   数据传输，支持触摸屏 (XPT2046) 手写绘图。适用于鱼缸控制器或其他嵌入式显示场景。

2. 硬件外设

   外设      │ 接口         │ 说明
   ──────────┼──────────────┼──────────────────────────────
   LED0      │ PB5          │ 板载状态指示灯
   LED1      │ PE5          │ 板载状态指示灯
   LCD       │ SPI1 + DMA   │ ST7735S 1.8寸 128x160
   TOUCH     │ SPI1 + GPIO  │ XPT2046 电阻触摸屏
   USART1    │ PA9(TX)      │ 串口打印/调试

3. LCD 引脚定义 (ST7735S)

   LCD引脚  │ STM32引脚   │ 功能
   ─────────┼─────────────┼────────────────
   SCL/SCLK │ PA5         │ SPI1_SCK
   SDI/MOSI │ PA7         │ SPI1_MOSI (主机输出)
   SDO/MISO │ PA6         │ SPI1_MISO (主机输入)
   RES      │ PD4         │ 复位控制
   DC       │ PD15        │ 数据/命令选择
   BLK      │ PD1         │ 背光控制
   CS1      │ PE10        │ LCD 片选
   CS2      │ PE12        │ 触摸片选 (XPT2046 TCS)
   PEN      │ PE14        │ 触摸中断 (输入, 按下时电平变化)

   SPI配置: 硬件SPI1, 主机模式, 8/16位可切换
   - 普通模式: 8位传输, 写命令/数据
   - DMA模式: 16位传输, 快速刷屏/显示图片
   - MISO: LCD 用不到(只写), 但触摸 XPT2046 需要 MISO 回传坐标数据

4. 触摸引脚定义 (XPT2046)

   触摸引脚 │ STM32引脚   │ 功能
   ─────────┼─────────────┼────────────────
   TCS      │ PE12        │ 片选 (软件控制)
   PEN      │ PE14        │ 中断/触摸检测 (输入)
   SCLK     │ PA5         │ 共享SPI1_SCK
   MOSI     │ PA7         │ 共享SPI1_MOSI
   MISO     │ PA6         │ 共享SPI1_MISO

   注意: XPT2046 和 LCD 共用 SPI1 总线，通过不同的片选信号(CS)分时访问。
   读取触摸时需要降低SPI速度 (32分频)，读取后恢复高速 (4分频)。

5. DMA 配置

   DMA通道   │ 外设        │ 用途               │ 数据宽度
   ──────────┼─────────────┼───────────────────┼───────────
   DMA1_CH3  │ SPI1_TX     │ 图片显示           │ 8位
   DMA1_CH3  │ SPI1_TX     │ 纯色填充           │ 16位

   - MYDMA_Config():  8位模式, 内存地址递增 (图片数据 → SPI1->DR)
   - MYDMA_Config1(): 16位模式, 内存地址不递增 (单一颜色值 → SPI1->DR)
   - LCD_Fill() 切换SPI为16位模式 → DMA填充 → 切回8位模式

6. LCD 驱动功能

   - 基本绘图: 画点、画线、画圆、填充矩形
   - 字符显示: ASCII (6x12, 8x16, 12x24, 16x32)
   - 汉字显示: (12x12, 16x16, 24x24, 32x32)
   - 图片显示: 全屏/指定区域
   - 触摸绘图: 手写画线 (TP_DrawRoughLine)

   横竖屏: 通过 USE_HORIZONTAL 宏配置 (0/1=横屏128x160, 2/3=竖屏160x128)

7. 串口 (USART1)

   - 波特率: 115200
   - 引脚: PA9(TX), PA10(RX)
   - 支持 printf 重定向 (半主机模式)
   - 用于调试信息输出

8. 项目文件结构

   ├── CORE/               CMSIS 核心文件
   │   ├── core_cm3.c/h    Cortex-M3 内核访问层
   │   ├── startup_stm32f10x_hd.s      Keil启动文件 (ARMCC格式)
   │   └── startup_stm32f10x_hd_gcc.s  GCC启动文件 (GAS格式)
   ├── HARDWARE/           硬件驱动
   │   ├── DMA/            DMA驱动
   │   ├── LCD/            LCD驱动 (含字库和图片数据)
   │   ├── LED/            LED驱动
   │   ├── SPI/            SPI驱动
   │   └── TOUCH/          触摸驱动 (XPT2046)
   ├── STM32F10x_FWLib/    STM32标准外设库
   ├── SYSTEM/             系统支持
   │   ├── delay/          延时函数 (SysTick)
   │   ├── sys/            系统配置 (NVIC/位带操作)
   │   └── usart/          串口驱动
   ├── USER/               用户代码
   │   ├── main.c          主程序
   │   ├── LCD.uvprojx     Keil uVision5 项目文件
   │   └── stm32f10x_conf.h  外设配置头文件
   ├── build.ps1           PowerShell 编译脚本 (GCC)
   └── stm32f103ze.ld      GCC 链接脚本 (512K Flash, 64K RAM)

9. 编译方式

   KEIL: 打开 USER/LCD.uvprojx → 直接编译 (使用ARMCC V5)
   GCC:  在 VS Code 中按 Ctrl+Shift+B 或运行:
          .\build.ps1       (PowerShell, 无需WSL)

   输出文件 (OBJ/ 目录):
     - 1.8LCD_SPI_DMA.elf   ELF调试文件
     - 1.8LCD_SPI_DMA.hex   HEX固件 (Keil/ST-Link烧录)
     - 1.8LCD_SPI_DMA.bin   BIN固件

10. 注意事项
    - 首次使用 GCC 编译时，build.ps1 会自动创建 OBJ 目录
    - core_cm3.c 中的 strexb/strexh 内联汇编已添加 `&` 约束以兼容 GCC
      (仅 GNUC 段，不影响 Keil/ARMCC 编译)
    - 启动文件: Keil用 startup_stm32f10x_hd.s, GCC用 startup_stm32f10x_hd_gcc.s
    - 触摸校准: 宏 Adujust=1 使用默认参数, =0 进入手动校准

================================================================================
