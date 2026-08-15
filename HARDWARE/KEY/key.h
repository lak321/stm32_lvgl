/**
 * @file key.h
 * @brief 鱼缸控制器按键驱动
 *
 * 硬件连接 (根据原理图 SCH_Schematic1_2026-07-26):
 *   KEY1 → PC5 (引脚25)  4.7kΩ上拉, 低电平有效
 *   KEY2 → PC6 (引脚37)  4.7kΩ上拉, 低电平有效
 *   KEY3 → PC7 (引脚38)  4.7kΩ上拉, 低电平有效
 *   KEY4 → PC8 (引脚39)  4.7kΩ上拉, 低电平有效
 *
 * 按键类型: KEY-6*6*9.5 轻触按键
 * 电气特性: 按下=低电平(GND), 松开=高电平(VCC3.3, 外部上拉)
 */
#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

/* 按键数量 */
#define KEY_NUM     4

/* 按键 ID 定义 */
typedef enum {
    KEY_ID_1 = 0,   /* 设置/确认 */
    KEY_ID_2 = 1,   /* 加/上 */
    KEY_ID_3 = 2,   /* 减/下 */
    KEY_ID_4 = 3,   /* 返回/退出 */
} key_id_t;

/* 按键状态 */
typedef enum {
    KEY_RELEASED = 0,   /* 松开 */
    KEY_PRESSED  = 1,   /* 按下 */
} key_state_t;

/* 按键事件 */
typedef enum {
    KEY_EVENT_NONE      = 0,    /* 无事件 */
    KEY_EVENT_PRESSED   = 1,    /* 按下 */
    KEY_EVENT_RELEASED  = 2,    /* 松开 */
    KEY_EVENT_LONG_PRESS = 3,   /* 长按 (>1s) */
} key_event_t;

/* 按键扫描结果结构体 */
typedef struct {
    key_state_t state[KEY_NUM];     /* 当前电平状态 */
    key_event_t event[KEY_NUM];     /* 事件 */
    uint32_t    press_tick[KEY_NUM]; /* 按下时刻 (lv_tick) */
} key_scan_t;

/* 外部全局变量 */
extern key_scan_t g_key;

/* 函数声明 */

/**
 * @brief 初始化按键IO (PC5-PC8 上拉输入)
 */
void KEY_Init(void);

/**
 * @brief 按键扫描 (去抖处理), 建议每10ms调用一次
 *        需要配合 lv_tick_get() 或定时器使用
 */
void KEY_Scan(void);

/**
 * @brief 获取指定按键状态
 * @param key 按键ID
 * @return 当前状态
 */
key_state_t KEY_GetState(key_id_t key);

/**
 * @brief 获取指定按键事件
 * @param key 按键ID
 * @return 事件类型 (读取后清除)
 */
key_event_t KEY_GetEvent(key_id_t key);

/**
 * @brief 检查是否有按键按下
 * @retval 0=无按键按下, 非0=有按键按下
 */
uint8_t KEY_AnyPressed(void);

#endif /* __KEY_H */
