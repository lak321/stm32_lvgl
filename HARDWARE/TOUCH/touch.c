#include "touch.h"
#include "lcd_init.h"
#include "lcd.h"
#include "delay.h"
#include "stdlib.h"
#include "math.h"
#include "spi.h"
#include "stdio.h"
_m_tp_dev tp_dev=
{
	TP_Init,
	TP_Scan,
	TP_Adjust,
	0,
	0,
	0,
	0,
	0,
	0,
	0,
	0,
};

#if USE_HORIZONTAL==0||USE_HORIZONTAL==1
u8 CMD_RDX=0XD0;
u8 CMD_RDY=0X90;

#else
u8 CMD_RDX=0X90;
u8 CMD_RDY=0XD0;
#endif

//SPI写命令
//向触摸芯片IC写1byte数据
//num:要写的数据
void TP_Write_Byte(u8 num)
{
	 SPI1_ReadWriteByte(num);
}
//SPI读数据
//从触摸芯片IC读取adc值
//CMD:命令
//返回值:读取到的数据
u16 TP_Read_AD(u8 CMD)
{
	u16 Num=0;
	LCD_SCLK_Clr();		//驱动器时钟
	LCD_MOSI_Clr(); 	//发送输出命令
	TCS=0; 		//选中触摸芯片
	TP_Write_Byte(CMD);//发送命令字
	delay_us(6);
	LCD_SCLK_Clr();
	delay_us(1);
	LCD_SCLK_Set();		//产生1个时钟，清除BUSY
	delay_us(1);
	LCD_SCLK_Clr();
 	Num=SPI1_ReadWriteByte(0xff)<<8;
	Num|=SPI1_ReadWriteByte(0xff);
	Num>>=4;   	//只有高12位有效.
	TCS=1;		//释放片选
	return(Num);
}
//读取一个坐标值(x或者y)
//连续读取READ_TIMES次数据,对这些数据排序,
//然后去掉最小和最大的LOST_VAL个数,取平均值
//xy:指令（CMD_RDX/CMD_RDY）
//返回值:读取到的数据
#define READ_TIMES 5 	//读取次数
#define LOST_VAL 1	  	//弃除值
u16 TP_Read_XOY(u8 xy)
{
	u16 i, j;
	u16 buf[READ_TIMES];
	u16 sum=0;
	u16 temp;
	for(i=0;i<READ_TIMES;i++)buf[i]=TP_Read_AD(xy);
	for(i=0;i<READ_TIMES-1; i++)//排序
	{
		for(j=i+1;j<READ_TIMES;j++)
		{
			if(buf[i]>buf[j])//升序排列
			{
				temp=buf[i];
				buf[i]=buf[j];
				buf[j]=temp;
			}
		}
	}
	sum=0;
	for(i=LOST_VAL;i<READ_TIMES-LOST_VAL;i++)sum+=buf[i];
	temp=sum/(READ_TIMES-2*LOST_VAL);
	return temp;
}
//读取x,y坐标
//最小值不能超过100.
//x,y:读取到的坐标值
//返回值:0,失败;1,成功
u8 TP_Read_XY(u16 *x,u16 *y)
{
	u16 xtemp,ytemp;
	xtemp=TP_Read_XOY(CMD_RDX);
	ytemp=TP_Read_XOY(CMD_RDY);
	*x=xtemp;
	*y=ytemp;
	return 1;//读取成功
}
//连续2次读取触摸IC,两次的偏差不能超过
//ERR_RANGE,如果满足,则认为读数正确,否则保留.
//该函数能大大提高准确率
//x,y:读取到的坐标值
//返回值:0,失败;1,成功
#define ERR_RANGE 120 //误差范围 (快速滑动时采样偏差较大, 适当放宽保证滑动坐标连续)
u8 TP_Read_XY2(u16 *x,u16 *y)
{
	u16 x1,y1;
 	u16 x2,y2;
 	u8 flag;
	SPI1_SetSpeed(SPI_BaudRatePrescaler_32);//SPI 32分频
	flag=TP_Read_XY(&x1,&y1);
	if(flag==0){SPI1_SetSpeed(SPI_BaudRatePrescaler_4);return(0);}
	flag=TP_Read_XY(&x2,&y2);
	if(flag==0){SPI1_SetSpeed(SPI_BaudRatePrescaler_4);return(0);}
	SPI1_SetSpeed(SPI_BaudRatePrescaler_4);//SP1  4分频
	if(((x2<=x1&&x1<x2+ERR_RANGE)||(x1<=x2&&x2<x1+ERR_RANGE))//前后两次采样在+-50内
	&&((y2<=y1&&y1<y2+ERR_RANGE)||(y1<=y2&&y2<y1+ERR_RANGE)))
	{
		*x=(x1+x2)/2;
		*y=(y1+y2)/2;
		return 1;
	}else return 0;
}
//////////////////////////////////////////////////////////////////////////////////
//与LCD有关的函数
//画一个触摸点
//用于校准
//x,y:坐标
//color:颜色
void TP_Drow_Touch_Point(u16 x,u16 y,u16 color)
{
	LCD_DrawLine(x-12,y,x+13,y,color);//横线
	LCD_DrawLine(x,y-12,x,y+13,color);//竖线
	LCD_DrawPoint(x+1,y+1,color);
	LCD_DrawPoint(x-1,y+1,color);
	LCD_DrawPoint(x+1,y-1,color);
	LCD_DrawPoint(x-1,y-1,color);
	Draw_Circle(x,y,6,color);//画空心圆
}
//画一个大点(2*2的点)
//x,y:坐标
//color:颜色
void TP_Draw_Big_Point(u16 x,u16 y,u16 color)
{
	LCD_DrawPoint(x,y,color);//中心点
	LCD_DrawPoint(x+1,y,color);
	LCD_DrawPoint(x,y+1,color);
	LCD_DrawPoint(x+1,y+1,color);
}

/******************************************************************************
      函数说明:画线
      入口数据:x1,y1   起始坐标
                x2,y2   终止坐标
                color   线的颜色
      返回值:  无
******************************************************************************/
void LCD_DrawRoughLine(u16 x1,u16 y1,u16 x2,u16 y2,u16 color)
{
	u16 t;
	int xerr=0,yerr=0,delta_x,delta_y,distance;
	int incx,incy,uRow,uCol;
	delta_x=x2-x1; //计算坐标差
	delta_y=y2-y1;
	uRow=x1;//起点坐标
	uCol=y1;
	if(delta_x>0)incx=1; //设置单步方向
	else if (delta_x==0)incx=0;//垂直线
	else {incx=-1;delta_x=-delta_x;}
	if(delta_y>0)incy=1;
	else if (delta_y==0)incy=0;//水平线
	else {incy=-1;delta_y=-delta_y;}
	if(delta_x>delta_y)distance=delta_x; //选取基本增量坐标轴
	else distance=delta_y;
	for(t=0;t<distance+1;t++)
	{
		TP_Draw_Big_Point(uRow,uCol,color);//画点
		xerr+=delta_x;
		yerr+=delta_y;
		if(xerr>distance)
		{
			xerr-=distance;
			uRow+=incx;
		}
		if(yerr>distance)
		{
			yerr-=distance;
			uCol+=incy;
		}
	}
}
//////////////////////////////////////////////////////////////////////////////////
//触摸屏扫描
//tp:0,屏幕坐标;1,物理坐标(校准等特殊场合)
//返回值:当前触屏状态.
//0,触屏无触摸;1,触屏有触摸
u8 TP_Scan(u8 tp)
{
	if(PEN==0)//有按下
	{
		u8 ok = TP_Read_XY2(&tp_dev.x[0],&tp_dev.y[0]);//读取坐标
		if(ok && tp==0)//读取成功且要屏幕坐标
		{
			tp_dev.x[0]=tp_dev.xfac*tp_dev.x[0]+tp_dev.xoff;
			tp_dev.y[0]=tp_dev.yfac*tp_dev.y[0]+tp_dev.yoff;
		}
		/* 无论校验是否成功, 只要 PEN 检测到按下就置按下标志,
		 * 保证触摸事件不丢失 (校验失败仅坐标保持上次值) */
		if((tp_dev.sta&TP_PRES_DOWN)==0)//之前没有被按下
		{
			tp_dev.sta=TP_PRES_DOWN|TP_CATH_PRES;//按下
			tp_dev.x[4]=tp_dev.x[0];//记录第一次按下时的坐标
			tp_dev.y[4]=tp_dev.y[0];
		}
	}else
	{
		if(tp_dev.sta&TP_PRES_DOWN)//之前是被按下的
		{
			tp_dev.sta&=~(1<<7);//标记现在松开
		}else//之前就没有被按下
		{
			tp_dev.x[4]=0;
			tp_dev.y[4]=0;
			tp_dev.x[0]=0xffff;
			tp_dev.y[0]=0xffff;
		}
	}
	return tp_dev.sta&TP_PRES_DOWN;//返回当前的触屏状态
}

//触摸屏校准函数
//得到四个校准参数
void TP_Adjust(void)
{
	u16 pos_temp[4][2];//坐标缓存值
	u8  cnt=0;
	u16 d1,d2;
	u32 tem1,tem2;
	double fac;
 	cnt=0;
  LCD_Fill(0,0,LCD_W,LCD_H,WHITE);//清屏
	LCD_ShowString(5,40,"Please adjust!",RED,WHITE,16,0);//显示提示信息
	TP_Drow_Touch_Point(20,20,RED);//画点1
	tp_dev.sta=0;//无触摸屏信号
	tp_dev.xfac=0;//xfac用来标记是否校准过,故校准之前必须清零!否则会出错
	while(1)//如果超过10秒没有按下,则自动退出
	{
		tp_dev.scan(1);//扫描物理坐标
		if((tp_dev.sta&0xc0)==TP_CATH_PRES)//按键按下了(此时松开时记录)
		{
			tp_dev.sta&=~(1<<6);//标记按键已经被处理过了.

			pos_temp[cnt][0]=tp_dev.x[0];
			pos_temp[cnt][1]=tp_dev.y[0];
			cnt++;
			switch(cnt)
			{
				case 1:
					TP_Drow_Touch_Point(20,20,WHITE);				//清除点1
					TP_Drow_Touch_Point(LCD_W-20,20,RED);	//画点2
					break;
				case 2:
 					TP_Drow_Touch_Point(LCD_W-20,20,WHITE);	//清除点2
					TP_Drow_Touch_Point(20,LCD_H-20,RED);	//画点3
					break;
				case 3:
 					TP_Drow_Touch_Point(20,LCD_H-20,WHITE);			//清除点3
 					TP_Drow_Touch_Point(LCD_W-20,LCD_H-20,RED);	//画点4
					break;
				case 4:	 //全部四个点已经得到
		    //对边相等
					tem1=abs(pos_temp[0][0]-pos_temp[1][0]);//x1-x2
					tem2=abs(pos_temp[0][1]-pos_temp[1][1]);//y1-y2
					tem1*=tem1;
					tem2*=tem2;
					d1=sqrt(tem1+tem2);//得到1,2的距离

					tem1=abs(pos_temp[2][0]-pos_temp[3][0]);//x3-x4
					tem2=abs(pos_temp[2][1]-pos_temp[3][1]);//y3-y4
					tem1*=tem1;
					tem2*=tem2;
					d2=sqrt(tem1+tem2);//得到3,4的距离
					fac=(float)d1/d2;
					if(fac<0.95||fac>1.05||d1==0||d2==0)//不合格
					{
						cnt=0;
 				    TP_Drow_Touch_Point(LCD_W-20,LCD_H-20,WHITE);	//清除点4
   	 				TP_Drow_Touch_Point(20,20,RED);								//画点1
						LCD_ShowString(5,40,"Adjust Filed! ",RED,WHITE,16,0);//校准失败显示
						LCD_ShowString(5,60,"Please Adjust!",RED,WHITE,16,0);//校准失败显示
						delay_ms(1000);
 						continue;
					}
					tem1=abs(pos_temp[0][0]-pos_temp[2][0]);//x1-x3
					tem2=abs(pos_temp[0][1]-pos_temp[2][1]);//y1-y3
					tem1*=tem1;
					tem2*=tem2;
					d1=sqrt(tem1+tem2);//得到1,3的距离

					tem1=abs(pos_temp[1][0]-pos_temp[3][0]);//x2-x4
					tem2=abs(pos_temp[1][1]-pos_temp[3][1]);//y2-y4
					tem1*=tem1;
					tem2*=tem2;
					d2=sqrt(tem1+tem2);//得到2,4的距离
					fac=(float)d1/d2;
					if(fac<0.95||fac>1.05)//不合格
					{
						cnt=0;
 				    TP_Drow_Touch_Point(LCD_W-20,LCD_H-20,WHITE);	//清除点4
   	 				TP_Drow_Touch_Point(20,20,RED);								//画点1
						LCD_ShowString(5,40,"Adjust Filed! ",RED,WHITE,16,0);//校准失败显示
						LCD_ShowString(5,60,"Please Adjust!",RED,WHITE,16,0);//校准失败显示
						delay_ms(1000);
						continue;
					}//正确

					//对角相等
					tem1=abs(pos_temp[1][0]-pos_temp[2][0]);//x1-x3
					tem2=abs(pos_temp[1][1]-pos_temp[2][1]);//y1-y3
					tem1*=tem1;
					tem2*=tem2;
					d1=sqrt(tem1+tem2);//得到1,4的距离

					tem1=abs(pos_temp[0][0]-pos_temp[3][0]);//x2-x4
					tem2=abs(pos_temp[0][1]-pos_temp[3][1]);//y2-y4
					tem1*=tem1;
					tem2*=tem2;
					d2=sqrt(tem1+tem2);//得到2,3的距离
					fac=(float)d1/d2;
					if(fac<0.95||fac>1.05)//不合格
					{
						cnt=0;
 				    TP_Drow_Touch_Point(LCD_W-20,LCD_H-20,WHITE);	//清除点4
   	 				TP_Drow_Touch_Point(20,20,RED);								//画点1
						LCD_ShowString(5,40,"Adjust Filed! ",RED,WHITE,16,0);//校准失败显示
						LCD_ShowString(5,60,"Please Adjust!",RED,WHITE,16,0);//校准失败显示
						delay_ms(1000);
 						continue;
					}//正确
					//计算结果
					tp_dev.xfac=(float)(LCD_W-40)/(pos_temp[1][0]-pos_temp[0][0]);//得到xfac
					tp_dev.xoff=(LCD_W-tp_dev.xfac*(pos_temp[1][0]+pos_temp[0][0]))/2;//得到xoff

					tp_dev.yfac=(float)(LCD_H-40)/(pos_temp[2][1]-pos_temp[0][1]);//得到yfac
					tp_dev.yoff=(LCD_H-tp_dev.yfac*(pos_temp[2][1]+pos_temp[0][1]))/2;//得到yoff

					TP_Drow_Touch_Point(LCD_W-20,LCD_H-20,WHITE);	//清除点4
					LCD_ShowString(5,40," Adjust OK!   ",RED,WHITE,16,0);//校准完成
					LCD_ShowString(5,60,"              ",RED,WHITE,16,0);//清除显示
					delay_ms(1000);
 					LCD_ShowString(5,40,"              ",RED,WHITE,16,0);//清除显示
					return;//校准完成
			}
		}
 	}
}
//触摸屏初始化
u8 TP_Init(void)
{
	u8 fac[20];
	u8 i;
	/* XPT2046 强制复位:
	 * 复位按钮只复位 MCU, 不复位外部 XPT2046 芯片。若 MCU 复位瞬间
	 * CS/SCLK 引脚浮空, 触摸芯片可能停在"命令解析到一半"的坏状态
	 * (触摸失效, 且按复位无法恢复, 只能断电重启)。
	 * 注意: SCLK(PA5)/MOSI(PA7) 已配置为 SPI1 复用功能, GPIO 写 ODR
	 * 对复用引脚无效, 不能用 GPIO 翻转产生时钟。必须用硬件 SPI 发送
	 * 字节产生真实 SCLK。
	 * 复位序列: 先 CS 高 (复位串行接口) 并延时, 再发 4 个 0x00 = 32 时钟。
	 * 用 0x00 而不是 0xFF: 0xFF 的 S 位=1 会启动一次真实 ADC 转换,
	 * 若 CS 在转换完成前拉高, 芯片停在"转换中" (PENIRQ 持续拉低),
	 * 反而把干净芯片搞坏。0x00 的 S 位=0 不启动转换, 只推进串行接口
	 * 时钟, 让卡住的状态机走到帧边界, 对干净芯片完全无害。CS 高复位
	 * 本身就能结束任何"转换中"状态。
	 * 用慢速 32 分频, 保证时钟沿正确到达 XPT2046。 */
	TCS=1;                    /* CS 高: 先复位串行接口 */
	delay_us(50);
	TCS=0;                    /* 选中触摸芯片 */
	SPI1_SetSpeed(SPI_BaudRatePrescaler_32);/* 慢速时钟 */
	for(i=0;i<4;i++){
		SPI1_ReadWriteByte(0x00);   /* S=0, 只产生时钟不启动转换 */
	}
	TCS=1;                    /* CS 上升沿: XPT2046 串行接口复位 */
	delay_us(50);
	SPI1_SetSpeed(SPI_BaudRatePrescaler_4);/* 恢复快速时钟给 LCD 用 */
	if(Adujust)
	{
		if(USE_HORIZONTAL==0)
		{//***不同的屏参数不同，原来的默认校准参数值或许不能让触摸准确，由于没有校准程序了，请使用固定的默认校准参数
			tp_dev.xfac=-0.080957;
			tp_dev.xoff=145;
			tp_dev.yfac=-0.090430;
			tp_dev.yoff=167;
		}else if(USE_HORIZONTAL==1)
		{//***不同的屏参数不同，原来的默认校准参数值或许不能让触摸准确，由于没有校准程序了，请使用固定的默认校准参数
			tp_dev.xfac=0.081031;
			tp_dev.xoff=-23;
			tp_dev.yfac=0.089753;
			tp_dev.yoff=-7;
		}else if(USE_HORIZONTAL==2)
		{//***不同的屏参数不同，原来的默认校准参数值或许不能让触摸准确，由于没有校准程序了，请使用固定的默认校准参数
			tp_dev.xfac=-0.088106;
			tp_dev.xoff=168;
			tp_dev.yfac=0.078712;
			tp_dev.yoff=-12;
		}else
		{//***不同的屏参数不同，原来的默认校准参数值或许不能让触摸准确，由于没有校准程序了，请使用固定的默认校准参数
			tp_dev.xfac=0.092237;
			tp_dev.xoff=-12;
			tp_dev.yfac=-0.076923;
			tp_dev.yoff=140;
		}
		return 0;
	}else
	{
		TP_Adjust();//屏幕校准
		//校准结果显示在LCD上，如果默认不需要校准，手动校准后请修改此处
		sprintf((char*)fac,"xfac:%10.6f",tp_dev.xfac);
		LCD_ShowString(10,LCD_H-118,fac,RED,WHITE,16,0);
		sprintf((char*)fac,"xoff:%d",tp_dev.xoff);
		LCD_ShowString(10,LCD_H-102,fac,RED,WHITE,16,0);
		sprintf((char*)fac,"yfac:%10.6f",tp_dev.yfac);
		LCD_ShowString(10,LCD_H-86,fac,RED,WHITE,16,0);
		sprintf((char*)fac,"yoff:%d",tp_dev.yoff);
		LCD_ShowString(10,LCD_H-70,fac,RED,WHITE,16,0);
		return 1;
	}
}
