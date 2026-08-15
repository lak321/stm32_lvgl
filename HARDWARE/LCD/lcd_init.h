#ifndef __LCD_INIT_H
#define __LCD_INIT_H

#include "sys.h"

#define USE_HORIZONTAL 2  // 0=竖屏, 1=横屏(硬件MV=1翻转, 160x128)


#if USE_HORIZONTAL==0
#define LCD_W 128
#define LCD_H 160
#elif USE_HORIZONTAL==1
#define LCD_W 160
#define LCD_H 128
#elif USE_HORIZONTAL==2
#define LCD_W 160
#define LCD_H 128
#else
#define LCD_W 128
#define LCD_H 160
#endif

//-----------------LCD端口定义----------------
// 注意: SPI数据线(SCLK, MOSI, MISO) 已改用硬件SPI1, 引脚为PA5, PA7, PA6
// LCD_SCLK_Clr/Set 和 LCD_MOSI_Clr/Set 宏定义在 spi.h 中

#define LCD_RES_Clr()  GPIO_ResetBits(GPIOD,GPIO_Pin_4)//RES
#define LCD_RES_Set()  GPIO_SetBits(GPIOD,GPIO_Pin_4)

#define LCD_DC_Clr()   GPIO_ResetBits(GPIOD,GPIO_Pin_15)//DC
#define LCD_DC_Set()   GPIO_SetBits(GPIOD,GPIO_Pin_15)

#define LCD_BLK_Clr()  GPIO_ResetBits(GPIOD,GPIO_Pin_1)//BLK
#define LCD_BLK_Set()  GPIO_SetBits(GPIOD,GPIO_Pin_1)

#define LCD_CS_Clr()   GPIO_ResetBits(GPIOE,GPIO_Pin_10)//CS1
#define LCD_CS_Set()   GPIO_SetBits(GPIOE,GPIO_Pin_10)

//触摸屏控制引脚 (XPT2046) - 保留原ZET6引脚
#define TCS  		PEout(12)  	//PE12  Touch CS
#define PEN  		PEin(14)    //PE14  Touch INT



void LCD_GPIO_Init(void);//初始化控制GPIO (不含SPI)
void LCD_Writ_Bus(u8 dat);//硬件SPI写入一个字节
void LCD_WR_DATA8(u8 dat);//写入一个字节
void LCD_WR_DATA(u16 dat);//写入两个字节
void LCD_WR_REG(u8 dat);//写入一个指令
void LCD_Address_Set(u16 x1,u16 y1,u16 x2,u16 y2);//设置坐标函数
void LCD_Init(void);//LCD初始化
#endif
