/**
 * @file lv_port_indev.c
 * LVGL 输入设备驱动移植 - XPT2046 触摸屏
 */

/*********************
 *      INCLUDES
 *********************/
#include "lv_port_indev.h"
#include "touch.h"    /* tp_dev */

/**********************
 *  STATIC VARIABLES
 **********************/
static lv_indev_drv_t indev_drv;

/**********************
 *  STATIC PROTOTYPES
 **********************/
static void touch_init(void);
static void touch_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data);

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void lv_port_indev_init(void)
{
    /* 触摸已在 main 中通过 TP_Init() 初始化 */
    // touch_init();

    /* 注册触摸输入设备 */
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = touch_read;
    lv_indev_drv_register(&indev_drv);
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

static void touch_init(void)
{
    /* 触摸初始化已在 main 中完成 */
}

/**
 * LVGL 触摸读取回调
 * 返回触摸点坐标和按下状态
 */
static void touch_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    static uint16_t last_x = 0;
    static uint16_t last_y = 0;

    /* 扫描触摸
     * FreeRTOS 移植后, SysTick(1ms) 和 TIM4(1ms) 周期中断会打断
     * XPT2046 的 SPI 时序读取, 导致 TP_Read_XY2 校验失败、触摸失效。
     * 触摸扫描期间关闭全局中断保护时序 (扫描耗时 ~几百 us, 可接受)。
     */
    __disable_irq();
    tp_dev.scan(0);
    __enable_irq();

    if (tp_dev.sta & TP_PRES_DOWN)
    {
        /* 按下时直接用最新坐标 (滑动时保持连续, 便于 LVGL 判定拖动手势) */
        if (tp_dev.x[0] != 0xffff && tp_dev.y[0] != 0xffff) {
            last_x = tp_dev.x[0];
            last_y = tp_dev.y[0];
        }
        data->point.x = last_x;
        data->point.y = last_y;
        data->state = LV_INDEV_STATE_PR;

        /* 打印触摸坐标（用于调试） */
        // printf("Touch: x=%d y=%d\n", last_x, last_y);
    }
    else
    {
        data->point.x = last_x;
        data->point.y = last_y;
        data->state = LV_INDEV_STATE_REL;
    }
}
