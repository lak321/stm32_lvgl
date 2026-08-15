/**
 * @file lv_port_disp.c
 * LVGL 显示驱动移植 - 1.8" LCD (128x160 RGB565)
 * 使用硬件 SPI + DMA
 * 同时提供 TIM4 1ms 滴答供 LVGL 使用
 */

/*********************
 *      INCLUDES
 *********************/
#include "lv_port_disp.h"
#include "lcd.h"
#include "lcd_init.h"
#include "spi.h"
#include "dma.h"
#include "stm32f10x.h"
#include "stm32f10x_dma.h"

/*********************
 *      DEFINES
 *********************/

/**********************
 *  STATIC VARIABLES
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/
static void disp_init(void);
static void disp_flush(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p);
static void tick_init(void);
// Use NVIC_Configuration from sys.h instead

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void lv_port_disp_init(void)
{
    /* LCD 已在 main 中初始化，这里不需要重复初始化 */
    // disp_init();

    /* 初始化 LVGL 滴答定时器 (TIM4, 1ms) */
    tick_init();

    /* 横屏 160x128: 缓冲区宽度必须 >= 屏宽 160, 否则右侧显示异常
     * 双缓冲 160x16: 保持较大条带, 快速滑动/翻页动画不产生形变
     * (曾试 160x8 省 5KB, 滑动时图标有形变, 已恢复) */
    static lv_disp_draw_buf_t draw_buf_dsc;
    static lv_color_t buf_1[160 * 16];
    static lv_color_t buf_2[160 * 16];

    lv_disp_draw_buf_init(&draw_buf_dsc, buf_1, buf_2, 160 * 16);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.draw_buf = &draw_buf_dsc;
    disp_drv.flush_cb = disp_flush;
    disp_drv.hor_res = 160;
    disp_drv.ver_res = 128;
    disp_drv.offset_x = 0;
    disp_drv.offset_y = 0;

    lv_disp_drv_register(&disp_drv);
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

static void disp_init(void)
{
    /* LCD 初始化已在 main 中通过 LCD_Init() 完成 */
}

/**
 * LVGL 的刷屏回调
 * 当 LVGL 渲染完一部分画面时调用此函数将数据发送到 LCD
 *
 * 性能优化: 原实现逐字节 SPI 写入 (全屏 40960 次 SPI 事务, 卡顿根源),
 * 改用 DMA1_Channel3 (SPI1_TX) 一次性发送整个区域, 大幅提升刷新帧率。
 * 发送期间切 16 位 SPI 数据帧 (MSB 先出, 即高字节在前, 与逐字节
 * px[i]>>8 再 &0xFF 完全等效), DMA 以 HalfWord 搬运 RGB565 像素。
 *
 * 注意: 触摸与 LCD 共用 SPI1。DMA 只发不收, 但 SPI 是全双工, 每次发送
 * 接收寄存器都会收到垃圾数据且无人读取, 会置 OVR 溢出标志并禁用 SPI
 * 接收路径, 导致依赖 SPI 接收的触摸 (SPI1_ReadWriteByte 等 RXNE) 失效。
 * 因此每次 DMA 发送后必须读 DR+SR 清除 OVR。
 */
static void disp_flush(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p)
{
    uint16_t *px = (uint16_t *)color_p;
    uint32_t cnt = (area->x2 - area->x1 + 1) * (area->y2 - area->y1 + 1);

    LCD_Address_Set(area->x1, area->y1, area->x2, area->y2);

    /* 一次拉低 CS, DMA 连续发送所有像素, 最后才拉高 */
    LCD_CS_Clr();
    SPI_Cmd(SPI1, DISABLE);
    SPI1->CR1 |= 1 << 11;                       /* DFF=1: SPI 16 位数据帧 (RGB565 一像素一帧) */
    SPI_Cmd(SPI1, ENABLE);
    MYDMA_Config_Buf(DMA1_Channel3, (u32)&SPI1->DR, (u32)px, (u16)cnt);
    SPI_I2S_DMACmd(SPI1, SPI_I2S_DMAReq_Tx, ENABLE);
    MYDMA_Enable(DMA1_Channel3);
    {
        uint32_t tout = 1000000;                 /* 超时保护, 防止 SPI 异常时死循环 */
        while (DMA_GetFlagStatus(DMA1_FLAG_TC3) == RESET && tout--) {}
    }
    DMA_ClearFlag(DMA1_FLAG_TC3);
    {
        uint32_t tout = 1000000;
        while (SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_BSY) == SET && tout--) {}  /* 等最后一帧移位完成 */
    }
    SPI_I2S_DMACmd(SPI1, SPI_I2S_DMAReq_Tx, DISABLE);
    LCD_CS_Set();

    /* 清除 OVR: 先读 DR 再读 SR (参考手册清除顺序), 恢复 SPI 接收路径 */
    (void)SPI1->DR;
    (void)SPI1->SR;

    SPI_Cmd(SPI1, DISABLE);
    SPI1->CR1 &= ~(1 << 11);                    /* DFF=0: 切回 8 位数据帧 (SPE=0 时改) */
    SPI_Cmd(SPI1, ENABLE);

    lv_disp_flush_ready(disp_drv);
}

/**
 * 初始化 TIM4 为 1ms 定时器，为 LVGL 提供滴答
 */
static void tick_init(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 使能 TIM4 时钟 (APB1) */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);

    /* 配置 TIM4: 72MHz / 72 = 1MHz, 计数 1000 = 1ms */
    TIM_TimeBaseStructure.TIM_Period = 1000 - 1;
    TIM_TimeBaseStructure.TIM_Prescaler = 72 - 1;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStructure);

    /* 使能 TIM4 更新中断 */
    TIM_ITConfig(TIM4, TIM_IT_Update, ENABLE);

    /* 配置 NVIC */
    NVIC_InitStructure.NVIC_IRQChannel = TIM4_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* 启动 TIM4 */
    TIM_Cmd(TIM4, ENABLE);
}

/**
 * TIM4 中断服务函数 - 在 stm32f10x_it.c 中声明
 * 在 TIM4_IRQHandler 中调用 lv_tick_inc(1)
 */
void TIM4_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM4, TIM_IT_Update) != RESET)
    {
        TIM_ClearITPendingBit(TIM4, TIM_IT_Update);
        lv_tick_inc(1);
    }
}
