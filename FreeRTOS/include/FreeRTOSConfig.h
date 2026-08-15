/*
    FreeRTOS V9.0.0 - Copyright (C) 2016 Real Time Engineers Ltd.
    All rights reserved

    VISIT http://www.FreeRTOS.org TO ENSURE YOU ARE USING THE LATEST VERSION.

    This file is part of the FreeRTOS distribution.

    FreeRTOS is free software; you can redistribute it and/or modify it under
    the terms of the GNU General Public License (version 2) as published by the
    Free Software Foundation >>>> AND MODIFIED BY <<<< the FreeRTOS exception.

    ***************************************************************************
    >>!   NOTE: The modification to the GPL is included to allow you to     !<<
    >>!   distribute a combined work that includes FreeRTOS without being   !<<
    >>!   obliged to provide the source code for proprietary components     !<<
    >>!   outside of the FreeRTOS kernel.                                   !<<
    ***************************************************************************

    FreeRTOS is distributed in the hope that it will be useful, but WITHOUT ANY
    WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
    FOR A PARTICULAR PURPOSE.  Full license text is available on the following
    link: http://www.freertos.org/a00114.html

    1 tab == 4 spaces!
*/

/* FreeRTOSConfig.h - STM32F103ZET6 鱼缸控制器 (LVGL) 配置
 * 基于正点原子 DOOR 工程的 FreeRTOS V9.0.0 配置移植
 *
 * 相对 DOOR 的改动:
 *   1. 去掉对 sys.h / usart.h 的依赖, 改为 stdint.h + extern SystemCoreClock
 *   2. configTOTAL_HEAP_SIZE: 20KB -> 16KB (RAM 预算: 基线 42.9KB + 堆 16KB = 58.9KB/64KB)
 *   3. configASSERT 改为死循环, 不依赖 printf
 */


#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include <stdint.h>
extern uint32_t SystemCoreClock;

/* 断言: 失败时关闭中断并死循环 (便于调试) */
#define configASSERT( x ) if( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); for( ;; ); }

/***************************************************************************************************************/
/*                                        FreeRTOS 基本功能配置选项                                            */
/***************************************************************************************************************/
#define configUSE_PREEMPTION					1                       //1使用抢占式内核,0使用协程
#define configUSE_TIME_SLICING					1						//1使用时间片调度(默认是使能的)
#define configUSE_PORT_OPTIMISED_TASK_SELECTION	1                       //1使用硬件方法选择下一个要运行的任务
                                                                        //一般用硬件的前导指令,如果没有使用的
                                                                        //MCU没有这些硬件指令的话此处应该设为0
#define configUSE_TICKLESS_IDLE					0                       //1启用低功耗tickless模式
#define configUSE_QUEUE_SETS					1                       //为1时启用队列
#define configCPU_CLOCK_HZ						(SystemCoreClock)       //CPU频率
#define configTICK_RATE_HZ						(1000)                  //时钟节拍频率,这里设置为1000,周期就是1ms
#define configMAX_PRIORITIES					(32)                    //可使用的最大优先级
#define configMINIMAL_STACK_SIZE				((unsigned short)130)   //空闲任务使用的堆栈大小
#define configMAX_TASK_NAME_LEN					(16)                    //任务名最大长度

#define configUSE_16_BIT_TICKS					0                       //系统节拍计数器变量类型:
                                                                        //1表示16位无符号型,0表示32位无符号型
#define configIDLE_SHOULD_YIELD					1                       //为1时空闲任务放弃CPU使用权给同优先级的用户任务
#define configUSE_TASK_NOTIFICATIONS            1                       //为1时使用任务通知功能,默认开启
#define configUSE_MUTEXES						1                       //为1时使用互斥信号量
#define configQUEUE_REGISTRY_SIZE				8                       //为0时表示不启用队列记录,大于0则记录
                                                                        //记录的队列和信号量个数
#define configCHECK_FOR_STACK_OVERFLOW			0                       //大于0时启用堆栈溢出检测功能,如果使用此功能
                                                                        //用户必须提供栈溢出钩子函数,如果使用的话
                                                                        //此值可以为1或者2,因为有两种检测方法
#define configUSE_RECURSIVE_MUTEXES				1                       //为1时使用递归互斥信号量
#define configUSE_MALLOC_FAILED_HOOK			0                       //1使用内存申请失败钩子函数
#define configUSE_APPLICATION_TASK_TAG			0
#define configUSE_COUNTING_SEMAPHORES			1                       //为1时使用计数信号量

/***************************************************************************************************************/
/*                                FreeRTOS 与内存管理有关的配置选项                                            */
/***************************************************************************************************************/
#define configSUPPORT_DYNAMIC_ALLOCATION        1                       //支持动态内存分配
/* 堆大小: 16KB -> 12KB (2026-08 优化 RAM)
 * 需求核算: gui 2K + ph 1K + key 0.5K + start 0.5K(建完即删) + idle 0.5K + timers 1K
 *           + 6 个 TCB ≈ 0.6K = 峰值约 6.1KB, 12KB 留 2 倍余量。
 * 上板后可用 xPortGetMinimumEverFreeHeapSize() 实测复核。 */
#define configTOTAL_HEAP_SIZE					((size_t)(12*1024))     //系统总共可用的堆大小

/***************************************************************************************************************/
/*                                FreeRTOS 与钩子函数有关的配置选项                                            */
/***************************************************************************************************************/
#define configUSE_IDLE_HOOK						0                       //1,使用空闲钩子,0,不使用
#define configUSE_TICK_HOOK						0                       //1,使用时间片钩子,0,不使用

/***************************************************************************************************************/
/*                                FreeRTOS 与运行时间和状态统计有关的配置选项                                  */
/***************************************************************************************************************/
#define configGENERATE_RUN_TIME_STATS	        0                       //为1时启用运行时间统计功能
#define configUSE_TRACE_FACILITY				1                       //为1启用可视化跟踪调试
#define configUSE_STATS_FORMATTING_FUNCTIONS	1                       //与configUSE_TRACE_FACILITY同时为1时,会编译下面3个函数
                                                                        //prvWriteNameToBuffer(),vTaskList(),
                                                                        //vTaskGetRunTimeStats()

/***************************************************************************************************************/
/*                                FreeRTOS 与协程有关的配置选项                                                */
/***************************************************************************************************************/
#define configUSE_CO_ROUTINES 			        0                       //为1时启用协程,启用协程以后就可以使用函数croutine.c
#define configMAX_CO_ROUTINE_PRIORITIES         ( 2 )                   //协程的有效优先级数目

/***************************************************************************************************************/
/*                                FreeRTOS 与软件定时器有关的配置选项                                          */
/***************************************************************************************************************/
#define configUSE_TIMERS				        1                               //为1时启用软件定时器
#define configTIMER_TASK_PRIORITY		        (configMAX_PRIORITIES-1)        //软件定时器优先级
#define configTIMER_QUEUE_LENGTH		        5                               //软件定时器队列长度
#define configTIMER_TASK_STACK_DEPTH	        (configMINIMAL_STACK_SIZE*2)    //软件定时器任务堆栈大小

/***************************************************************************************************************/
/*                                FreeRTOS 可选函数配置选项                                                    */
/***************************************************************************************************************/
#define INCLUDE_xTaskGetSchedulerState          1
#define INCLUDE_vTaskPrioritySet		        1
#define INCLUDE_uxTaskPriorityGet		        1
#define INCLUDE_vTaskDelete				        1
#define INCLUDE_vTaskCleanUpResources	        1
#define INCLUDE_vTaskSuspend			        1
#define INCLUDE_vTaskDelayUntil			        1
#define INCLUDE_vTaskDelay				        1
#define INCLUDE_eTaskGetState			        1
#define INCLUDE_xTimerPendFunctionCall	        1

/***************************************************************************************************************/
/*                                FreeRTOS 与中断有关的配置选项                                                */
/***************************************************************************************************************/
#ifdef __NVIC_PRIO_BITS
	#define configPRIO_BITS       		__NVIC_PRIO_BITS
#else
	#define configPRIO_BITS       		4
#endif

#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY			15                      //中断最低优先级
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY	5                       //系统可管理中断的最高优先级
#define configKERNEL_INTERRUPT_PRIORITY 		( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY 	( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )

/***************************************************************************************************************/
/*                                FreeRTOS 与中断服务函数有关的配置选项                                        */
/***************************************************************************************************************/
#define xPortPendSVHandler 	PendSV_Handler
#define vPortSVCHandler 	SVC_Handler

#endif /* FREERTOS_CONFIG_H */
