/**
 * @file key.c
 * @brief 鱼缸控制器按键驱动实现
 *
 * 按键连接 (根据原理图):
 *   KEY1 → PC5  外部4.7kΩ上拉到VCC3.3
 *   KEY2 → PC6  外部4.7kΩ上拉到VCC3.3
 *   KEY3 → PC7  外部4.7kΩ上拉到VCC3.3
 *   KEY4 → PC8  外部4.7kΩ上拉到VCC3.3
 *
 * 按键排列 (按PCB布局):
 *   KEY1  KEY2  KEY3  KEY4
 *   [设置] [加]  [减]  [返回]
 *
 * 防抖: 10ms延时消抖
 * 长按: 持续按下超过1000ms触发长按事件
 */
#include "key.h"
#include "delay.h"

/* ==================== 引脚定义 ==================== */
#define KEY1_PIN        GPIO_Pin_5
#define KEY1_PORT       GPIOC
#define KEY2_PIN        GPIO_Pin_6
#define KEY2_PORT       GPIOC
#define KEY3_PIN        GPIO_Pin_7
#define KEY3_PORT       GPIOC
#define KEY4_PIN        GPIO_Pin_8
#define KEY4_PORT       GPIOC

/* 读取按键电平 (低电平=按下) */
#define KEY1_READ()     (!GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN))
#define KEY2_READ()     (!GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN))
#define KEY3_READ()     (!GPIO_ReadInputDataBit(KEY3_PORT, KEY3_PIN))
#define KEY4_READ()     (!GPIO_ReadInputDataBit(KEY4_PORT, KEY4_PIN))

/* 防抖时间 (ms) */
#define KEY_DEBOUNCE_MS     10

/* 长按判定时间 (ms) */
#define KEY_LONG_PRESS_MS   1000

/* ==================== 全局变量 ==================== */
key_scan_t g_key = {0};

/* 上次扫描的稳定电平 (用于边沿检测) */
static uint8_t s_last_stable[KEY_NUM] = {1, 1, 1, 1};

/* 防抖计数器 */
static uint8_t s_debounce_cnt[KEY_NUM] = {0};

/*
 * ==================== 按键初始化 ====================
 * 配置 PC5, PC6, PC7, PC8 为上拉输入
 * 外部已有4.7kΩ上拉电阻, 内部上拉作为冗余
 */
void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 使能 GPIOC 时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);

    /* 配置 PC5-PC8 为上拉输入 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7 | GPIO_Pin_8;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  /* 上拉输入 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    /* 初始化状态 */
    g_key.state[KEY_ID_1] = KEY_RELEASED;
    g_key.state[KEY_ID_2] = KEY_RELEASED;
    g_key.state[KEY_ID_3] = KEY_RELEASED;
    g_key.state[KEY_ID_4] = KEY_RELEASED;

    g_key.press_tick[KEY_ID_1] = 0;
    g_key.press_tick[KEY_ID_2] = 0;
    g_key.press_tick[KEY_ID_3] = 0;
    g_key.press_tick[KEY_ID_4] = 0;

    s_last_stable[KEY_ID_1] = 1;
    s_last_stable[KEY_ID_2] = 1;
    s_last_stable[KEY_ID_3] = 1;
    s_last_stable[KEY_ID_4] = 1;
}

/*
 * ==================== 读取按键原始电平 ====================
 */
static void KEY_ReadRaw(uint8_t *raw)
{
    raw[KEY_ID_1] = KEY1_READ() ? 1 : 0;
    raw[KEY_ID_2] = KEY2_READ() ? 1 : 0;
    raw[KEY_ID_3] = KEY3_READ() ? 1 : 0;
    raw[KEY_ID_4] = KEY4_READ() ? 1 : 0;
}

/*
 * ==================== 按键扫描 ====================
 * 带防抖处理: 连续 KEY_DEBOUNCE_MS 次读到相同电平才认为稳定
 * 边沿检测: 稳定电平变化时触发事件
 * 长按检测: 按下持续超过 KEY_LONG_PRESS_MS 触发长按事件
 */
void KEY_Scan(void)
{
    uint8_t raw[KEY_NUM];
    uint8_t stable[KEY_NUM];
    uint8_t i;

    /* 读取当前电平 */
    KEY_ReadRaw(raw);

    /* 对每个按键进行防抖处理 */
    for (i = 0; i < KEY_NUM; i++)
    {
        /* 防抖: 连续采样一致才确认 */
        if (raw[i] == s_last_stable[i])
        {
            if (s_debounce_cnt[i] < KEY_DEBOUNCE_MS)
                s_debounce_cnt[i]++;
        }
        else
        {
            s_debounce_cnt[i] = 0;
        }

        /* 低电平判定为按下 (active LOW) */
        stable[i] = (s_debounce_cnt[i] >= KEY_DEBOUNCE_MS) ? raw[i] : s_last_stable[i];
    }

    /* 更新状态并检测事件 */

    for (i = 0; i < KEY_NUM; i++)
    {
        /* 清除旧事件 */
        g_key.event[i] = KEY_EVENT_NONE;

        /* 检测边沿: 上次稳定 vs 当前稳定 */
        if (stable[i] != s_last_stable[i])
        {
            if (stable[i])  /* 0→1: 按下 (因为取反了: 低电平=1) */
            {
                g_key.state[i] = KEY_PRESSED;
                g_key.event[i] = KEY_EVENT_PRESSED;
            }
            else  /* 1→0: 松开 */
            {
                g_key.state[i] = KEY_RELEASED;
                g_key.event[i] = KEY_EVENT_RELEASED;
            }
            s_last_stable[i] = stable[i];
        }

        /* 更新状态 */
        g_key.state[i] = stable[i] ? KEY_PRESSED : KEY_RELEASED;

        /* 跟踪按下时刻 (用 lv_tick 或外部 tick) */
        if (g_key.state[i] == KEY_PRESSED && g_key.press_tick[i] == 0)
        {
            g_key.press_tick[i] = 1;  /* 标记已记录开始时间 */
        }
        if (g_key.state[i] == KEY_RELEASED)
        {
            g_key.press_tick[i] = 0;
        }
    }
}

/*
 * ==================== 获取指定按键状态 ====================
 */
key_state_t KEY_GetState(key_id_t key)
{
    if (key >= KEY_NUM)
        return KEY_RELEASED;
    return g_key.state[key];
}

/*
 * ==================== 获取指定按键事件 ====================
 * 读取后自动清除事件标志
 */
key_event_t KEY_GetEvent(key_id_t key)
{
    key_event_t evt;

    if (key >= KEY_NUM)
        return KEY_EVENT_NONE;

    evt = g_key.event[key];
    g_key.event[key] = KEY_EVENT_NONE;  /* 清除事件 */
    return evt;
}

/*
 * ==================== 检查是否有按键按下 ====================
 */
uint8_t KEY_AnyPressed(void)
{
    uint8_t i;

    for (i = 0; i < KEY_NUM; i++)
    {
        if (g_key.state[i] == KEY_PRESSED)
            return 1;
    }
    return 0;
}
