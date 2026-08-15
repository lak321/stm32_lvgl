/**
 * @file rtc.h
 * @brief 鱼缸控制器 - 实时时钟 (RTC) 驱动
 *        STM32F103 内置 RTC: 32位秒计数器, 基准 1970-01-01 00:00:00
 *
 * 时钟源:
 *   - LSE 32.768kHz (优先, 板载晶振, 走时最准)
 *   - LSI 40kHz     (回退, 内部低速时钟, 无 LSE 晶振时使用, 精度略差)
 *
 * 时间通过 BKP_DR1 保存"已初始化"标志, 掉电后 (有备用电池) 时间不丢;
 * 若掉电后 VBAT 无电, 重新上电会回退到 RTC_Init() 传入的默认时间。
 */
#ifndef __RTC_H
#define __RTC_H

#include "stm32f10x.h"

/*
 * ======================================================================
 * 时间结构体 (与 GUI 的 gui_time_t 字段一致, 便于直接映射)
 * ======================================================================
 */
typedef struct {
    uint16_t year;      /* 年份, 如 2026 */
    uint8_t  month;     /* 月份 1~12 */
    uint8_t  day;       /* 日   1~31 */
    uint8_t  hour;      /* 时   0~23 */
    uint8_t  min;       /* 分   0~59 */
    uint8_t  sec;       /* 秒   0~59 */
    uint8_t  weekday;   /* 星期 1~7 (1=周一 ... 7=周日) */
} rtc_time_t;

/* RTC 时钟源选择结果 */
#define RTC_CLOCK_LSE  1   /* 使用了 LSE 32.768kHz */
#define RTC_CLOCK_LSI  2   /* 使用了 LSI 40kHz */

/* BKP_DR1 中保存的"RTC已初始化"魔数 */
#define RTC_BKP_MAGIC  0x5051

/*
 * ======================================================================
 * 外部全局变量
 * ======================================================================
 */
extern uint8_t g_rtc_clock;   /* 实际使用的时钟源: RTC_CLOCK_LSE / RTC_CLOCK_LSI */

/*
 * ======================================================================
 * 函数声明
 * ======================================================================
 */

/**
 * @brief 初始化 RTC
 *        优先配置 LSE 32.768kHz, 超时未就绪则回退 LSI 40kHz。
 *        首次上电 (BKP 无标志) 会以 default_t 设置初始时间。
 * @param default_t 首次上电使用的初始时间, 为 NULL 则用 {2026,1,1,0,0,0,0}
 */
void RTC_Init(rtc_time_t *default_t);

/**
 * @brief 读取当前时间
 * @param[out] t 填充的时间结构体 (不能为 NULL)
 * @retval 0=成功
 */
uint8_t RTC_GetTime(rtc_time_t *t);

/**
 * @brief 设置 RTC 时间
 * @param t 要设置的时间 (不能为 NULL)
 * @retval 0=成功
 */
uint8_t RTC_SetTime(rtc_time_t *t);

/**
 * @brief 时间结构体 → Unix 秒数
 */
uint32_t RTC_TimeToSec(rtc_time_t *t);

/**
 * @brief Unix 秒数 → 时间结构体
 */
void RTC_SecToTime(uint32_t sec, rtc_time_t *t);

#endif /* __RTC_H */
