/**
 * @file GUI_App.h
 * @brief 鱼缸控制器 - LVGL 用户界面
 *        4个页面: 欢迎、主界面、屏保、设置
 */
#ifndef __GUI_APP_H
#define __GUI_APP_H

#include "lvgl.h"

/**********************
 *  PAGE ID
 **********************/
typedef enum {
    PAGE_WELCOME = 0,
    PAGE_MAIN,
    PAGE_SCREENSAVER,
    PAGE_SETTINGS,
    PAGE_TIME_SET,
} gui_page_t;

/**********************
 *  设备状态结构体
 **********************/
typedef struct {
    /* 环境数据 */
    float   temperature;    /* 温度 ℃ */
    float   ph_value;       /* pH 值 */
    uint16_t tds_value;     /* TDS 值 (mg/L) */
    uint8_t  water_level;   /* 水位 (0~100%) */

    /* 设备开关 (0=关, 1=开) */
    uint8_t light;          /* 鱼缸灯 */
    uint8_t co2;            /* CO2 */
    uint8_t oxygen_pump;    /* 氧气泵 */
    uint8_t filter_pump;    /* 过滤泵 */
    uint8_t heater;         /* 鱼缸加热 */
    uint8_t feeder;         /* 自动喂食 */
    uint8_t water_refill;   /* 自动补水 */
    uint8_t water_drain;    /* 自动排水 */

    /* 报警阈值 */
    float   temp_alarm_high;
    float   temp_alarm_low;
    float   ph_alarm_high;
    float   ph_alarm_low;

    /* 定时开关配置 (小时, 分钟) */
    struct {
        uint8_t on_hour;
        uint8_t on_min;
        uint8_t off_hour;
        uint8_t off_min;
    } timer_light, timer_co2, timer_oxygen, timer_filter;
} gui_device_t;

/**********************
 *  时间结构体
 **********************/
typedef struct {
    uint16_t year;
    uint8_t  month;
    uint8_t  day;
    uint8_t  hour;
    uint8_t  min;
    uint8_t  sec;
    uint8_t  weekday;
} gui_time_t;

/**********************
 *  PUBLIC VARIABLES
 **********************/
extern gui_device_t g_dev;
extern gui_time_t   g_time;

/**********************
 *  PUBLIC FUNCTIONS
 **********************/

/**
 * @brief 创建 LVGL 用户界面
 */
void gui_app_create(void);

/**
 * @brief 页面切换
 * @param page 目标页面ID
 */
void gui_switch_to(gui_page_t page);

/**
 * @brief 更新设备状态 (定时器或外部事件调用)
 */
void gui_update_device(void);

/**
 * @brief 更新时间显示
 */
void gui_update_time(void);

/**
 * @brief 更新主界面数据 (时间/温度/pH/TDS/水位/设备状态)
 */
void gui_update_main(void);

#endif
