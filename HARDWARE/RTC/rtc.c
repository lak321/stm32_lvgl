/**
 * @file rtc.c
 * @brief 鱼缸控制器 - 实时时钟 (RTC) 驱动实现
 *
 * 基于 STM32 标准外设库 stm32f10x_rtc.c + stm32f10x_pwr.c + stm32f10x_bkp.c
 *
 * 时间基准: Unix 时间戳, RTC 计数器自 1970-01-01 00:00:00 每秒 +1。
 * 32 位计数器最大可到 2106 年, 对鱼缸控制器完全够用。
 *
 * 时钟源选择:
 *   - 优先 LSE (外部 32.768kHz 晶振), 走时最准;
 *   - 若 LSE 长时间不就绪 (板载无 32.768kHz 晶振), 自动回退 LSI (内部 40kHz)。
 */
#include "rtc.h"
#include "delay.h"
#include "stm32f10x_rtc.h"
#include "stm32f10x_pwr.h"
#include "stm32f10x_bkp.h"
#include <stddef.h>

/* 全局变量: 实际使用的时钟源 */
uint8_t g_rtc_clock = RTC_CLOCK_LSE;

/* 每月天数 (平年) */
static const uint8_t s_month_days[12] = {31,28,31,30,31,30,31,31,30,31,30,31};

/* ======================================================================
 * 内部函数
 * ====================================================================== */

/** 判断是否为闰年 */
static uint8_t rtc_is_leap(uint16_t year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

/** 计算某个日期是星期几 (1=周一 ... 7=周日), 使用 Sakamoto 算法 */
static uint8_t rtc_weekday(uint16_t y, uint8_t m, uint8_t d)
{
    static const uint8_t t[] = {0,3,2,5,0,3,5,1,4,6,2,4};
    uint16_t yy = y;
    if (m < 3) yy--;
    return (yy + yy/4 - yy/100 + yy/400 + t[m-1] + d) % 7 + 1;
}

/* ======================================================================
 * 公开函数
 * ====================================================================== */

/**
 * 时间结构体 → Unix 秒数
 */
uint32_t RTC_TimeToSec(rtc_time_t *t)
{
    uint16_t i;
    uint32_t days = 0;

    /* 计算 1970 到 t->year-1 的总天数 */
    for (i = 1970; i < t->year; i++)
        days += rtc_is_leap(i) ? 366 : 365;

    /* 加上当年已过去的完整月份天数 */
    for (i = 1; i < t->month; i++) {
        days += s_month_days[i-1];
        if (i == 2 && rtc_is_leap(t->year)) days += 1;  /* 闰年二月 */
    }

    /* 加上当月已过的天数 */
    days += (t->day - 1);

    return days * 86400UL + t->hour * 3600UL + t->min * 60UL + t->sec;
}

/**
 * Unix 秒数 → 时间结构体
 */
void RTC_SecToTime(uint32_t sec, rtc_time_t *t)
{
    uint32_t days = sec / 86400UL;
    uint32_t rem  = sec % 86400UL;
    uint16_t y    = 1970;
    uint8_t  m;

    /* 计算年份 */
    while (days >= (rtc_is_leap(y) ? 366 : 365)) {
        days -= rtc_is_leap(y) ? 366 : 365;
        y++;
    }
    t->year = y;

    /* 计算月份和日 */
    for (m = 1; m <= 12; m++) {
        uint8_t mdays = s_month_days[m-1];
        if (m == 2 && rtc_is_leap(y)) mdays = 29;
        if (days < mdays) break;
        days -= mdays;
    }
    t->month = m;
    t->day   = days + 1;

    /* 时分秒 */
    t->hour = rem / 3600UL;
    t->min  = (rem % 3600UL) / 60UL;
    t->sec  = rem % 60UL;

    t->weekday = rtc_weekday(t->year, t->month, t->day);
}

/**
 * 初始化 RTC
 */
void RTC_Init(rtc_time_t *default_t)
{
    rtc_time_t def;
    uint32_t timeout;

    /* 1. 使能 PWR 和 BKP 时钟 (APB1), 允许访问备份域 */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR | RCC_APB1Periph_BKP, ENABLE);
    PWR_BackupAccessCmd(ENABLE);

    /* 2. 尝试 LSE (32.768kHz 外部晶振) */
    RCC_LSEConfig(RCC_LSE_ON);
    timeout = 0xFFFFF;
    while (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET) {
        if (--timeout == 0) break;
    }

    if (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == SET) {
        /* LSE 就绪, 作为 RTC 时钟源 */
        RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
        g_rtc_clock = RTC_CLOCK_LSE;
    }
    else {
        /* LSE 不就绪 (无 32.768kHz 晶振), 回退 LSI (内部 40kHz) */
        RCC_LSEConfig(RCC_LSE_OFF);
        RCC_LSICmd(ENABLE);
        timeout = 0xFFFFF;
        while (RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET) {
            if (--timeout == 0) break;
        }
        RCC_RTCCLKConfig(RCC_RTCCLKSource_LSI);
        g_rtc_clock = RTC_CLOCK_LSI;
    }

    /* 3. 使能 RTC 时钟 */
    RCC_RTCCLKCmd(ENABLE);

    /* 4. 等待 RTC 寄存器同步 */
    RTC_WaitForSynchro();
    RTC_WaitForLastTask();

    /* 5. 首次上电配置: 设置预分频器和初始时间 */
    if (BKP_ReadBackupRegister(BKP_DR1) != RTC_BKP_MAGIC) {
        /* 进入配置模式 */
        RTC_EnterConfigMode();

        /* 预分频: LSE 32768 → 32767+1=32768 → 1Hz; LSI 40kHz → 39999+1=40000 → 1Hz */
        RTC_SetPrescaler((g_rtc_clock == RTC_CLOCK_LSE) ? 32767 : 39999);
        RTC_WaitForLastTask();

        /* 设置初始时间 */
        if (default_t == NULL) {
            def.year = 2026; def.month = 1; def.day = 1;
            def.hour = 0; def.min = 0; def.sec = 0;
            def.weekday = rtc_weekday(2026, 1, 1);
            default_t = &def;
        }
        RTC_SetCounter(RTC_TimeToSec(default_t));
        RTC_WaitForLastTask();

        /* 退出配置模式 */
        RTC_ExitConfigMode();

        /* 写初始化标志, 掉电 (VBAT有电) 后不再重复初始化 */
        BKP_WriteBackupRegister(BKP_DR1, RTC_BKP_MAGIC);
    }
}

/**
 * 读取当前时间
 */
uint8_t RTC_GetTime(rtc_time_t *t)
{
    if (t == NULL) return 1;
    RTC_SecToTime(RTC_GetCounter(), t);
    return 0;
}

/**
 * 设置 RTC 时间
 */
uint8_t RTC_SetTime(rtc_time_t *t)
{
    if (t == NULL) return 1;

    RTC_EnterConfigMode();
    RTC_SetCounter(RTC_TimeToSec(t));
    RTC_WaitForLastTask();
    RTC_ExitConfigMode();

    return 0;
}
