/**
 * @file main.c
 * @brief STM32F103ZET6 + 1.8" LCD + LVGL v8.3 + FreeRTOS V9.0.0
 *        硬件 SPI + DMA
 *
 * 功能: 初始化 LVGL，调用 GUI_App 创建用户界面
 * 触摸: XPT2046 触摸屏
 * 编译: Keil MDK (ARMCC) / GCC (PowerShell)
 *
 * FreeRTOS 移植:
 *   - gui_task   (prio 4):  LVGL 渲染 + 消费 PH 数据标志更新界面
 *   - ph_task    (prio 3):  PH 传感器读取 (每 500ms)
 *   - key_task   (prio 2):  按键扫描 (每 10ms)
 *   - LVGL 对象仅在 gui_task 中访问, 保证线程安全
 */
#include "delay.h"
#include "sys.h"
#include "led.h"
#include "lcd_init.h"
#include "lcd.h"
#include "touch.h"
#include "lvgl.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "GUI_App.h"
#include "ph_sensor.h"
#include "key.h"
#include "rtc.h"
#include "FreeRTOS.h"
#include "task.h"

/* 任务句柄 */
TaskHandle_t StartTask_Handler;
TaskHandle_t GUI_Task_Handler;
TaskHandle_t PH_Task_Handler;
TaskHandle_t KEY_Task_Handler;

/* PH 数据就绪标志 (ph_task 置位, gui_task 消费) */
static volatile uint8_t ph_data_ready = 0;

/* 任务函数声明 */
void start_task(void *pvParameters);
void gui_task(void *pvParameters);
void ph_task(void *pvParameters);
void key_task(void *pvParameters);

/* 任务配置 */
#define START_TASK_PRIO     1
#define START_STK_SIZE      128     /* 512 字节, 仅创建任务 */
#define GUI_TASK_PRIO       4
#define GUI_STK_SIZE        512     /* 2048 字节, LVGL 渲染 */
#define PH_TASK_PRIO        3
#define PH_STK_SIZE         256     /* 1024 字节, PH_ReadValues 局部数组 */
#define KEY_TASK_PRIO       2
#define KEY_STK_SIZE        128     /* 512 字节 */

int main(void)
{
    /* 中断分组: 全部 4 位为抢占优先级 (FreeRTOS 需要) */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
    delay_init();               /* 延时函数初始化 (FreeRTOS 版, 配置 SysTick) */

    /* 硬件初始化 (运行在主栈, 调度器启动前完成) */
    LED_Init();
    LCD_Init();
    LCD_Fill(0, 0, LCD_W, LCD_H, WHITE);
    LED0 = 0;

    /* 触摸初始化 */
    TP_Init();

    /* RTC 实时时钟初始化 (LSE 优先, 无晶振自动回退 LSI)
     * 用 g_time 的当前值作为首次上电初始时间 */
    {
        rtc_time_t init_t = {
            g_time.year, g_time.month, g_time.day,
            g_time.hour, g_time.min, g_time.sec, g_time.weekday
        };
        RTC_Init(&init_t);
    }

    /* LVGL 初始化 */
    lv_init();
    lv_port_disp_init();   /* 显示驱动 + TIM4 1ms 滴答 */
    lv_port_indev_init();  /* 触摸驱动 */

    /* 创建 LVGL 用户界面 (GUI_App.c) */
    gui_app_create();

    /* PH 传感器初始化 (USART1, 4800bps, 地址 0x01) */
    PH_Init(4800, 0x01);

    /* 按键初始化 (PC5-PC8) */
    KEY_Init();

    /* 创建起始任务并启动调度器 */
    xTaskCreate((TaskFunction_t )start_task,
                (const char*    )"start_task",
                (uint16_t       )START_STK_SIZE,
                (void*          )NULL,
                (UBaseType_t    )START_TASK_PRIO,
                (TaskHandle_t*  )&StartTask_Handler);
    vTaskStartScheduler();

    /* 正常不会到这里 */
    while (1);
}

/* 起始任务: 创建各工作任务后删除自身 */
void start_task(void *pvParameters)
{
    (void)pvParameters;
    taskENTER_CRITICAL();
    /* 创建 GUI 任务 (LVGL 渲染, 最高优先级) */
    xTaskCreate((TaskFunction_t )gui_task,
                (const char*    )"gui_task",
                (uint16_t       )GUI_STK_SIZE,
                (void*          )NULL,
                (UBaseType_t    )GUI_TASK_PRIO,
                (TaskHandle_t*  )&GUI_Task_Handler);
    /* 创建 PH 传感器任务 */
    xTaskCreate((TaskFunction_t )ph_task,
                (const char*    )"ph_task",
                (uint16_t       )PH_STK_SIZE,
                (void*          )NULL,
                (UBaseType_t    )PH_TASK_PRIO,
                (TaskHandle_t*  )&PH_Task_Handler);
    /* 创建按键任务 */
    xTaskCreate((TaskFunction_t )key_task,
                (const char*    )"key_task",
                (uint16_t       )KEY_STK_SIZE,
                (void*          )NULL,
                (UBaseType_t    )KEY_TASK_PRIO,
                (TaskHandle_t*  )&KEY_Task_Handler);
    vTaskDelete(StartTask_Handler); /* 删除起始任务 */
    taskEXIT_CRITICAL();
}

/* GUI 任务: LVGL 渲染循环 + 界面数据更新 */
void gui_task(void *pvParameters)
{
    (void)pvParameters;
    uint32_t time_tick = 0;
    while (1)
    {
        /* 消费 PH 数据就绪标志, 更新界面 (LVGL 对象只在本任务访问) */
        if (ph_data_ready)
        {
            ph_data_ready = 0;
            gui_update_device();
        }

        /* 每秒从 RTC 刷新一次时间显示 */
        if (++time_tick >= 200)   /* 每 200*5ms = 1s */
        {
            rtc_time_t now;
            time_tick = 0;
            if (RTC_GetTime(&now) == 0) {
                g_time.year    = now.year;
                g_time.month   = now.month;
                g_time.day     = now.day;
                g_time.hour    = now.hour;
                g_time.min     = now.min;
                g_time.sec     = now.sec;
                g_time.weekday = now.weekday;
            }
            gui_update_time();   /* 屏保时间 */
            gui_update_main();   /* 主界面数据 */
        }

        lv_timer_handler();
        vTaskDelay(5);
    }
}

/* PH 传感器任务: 每 500ms 读取一次 */
void ph_task(void *pvParameters)
{
    (void)pvParameters;
    while (1)
    {
        if (PH_ReadValues() == 0)
        {
            g_dev.ph_value    = g_ph_sensor.ph_value;
            g_dev.temperature = g_ph_sensor.temperature;
            ph_data_ready = 1;
        }
        vTaskDelay(500);
    }
}

/* 按键任务: 每 10ms 扫描一次 */
void key_task(void *pvParameters)
{
    (void)pvParameters;
    while (1)
    {
        KEY_Scan();
        vTaskDelay(10);
    }
}
