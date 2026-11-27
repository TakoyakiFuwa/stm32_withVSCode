#ifndef __UDEF_H__
#define __UDEF_H__
#include "stm32f1xx_hal.h"

/*
 *  信号输入：	采用定义GPIO与引脚的方式，在Uinput中将输入的电平转变为信号量
 *	 控制输出：	定义HAL_GPIO_WriteBit的方式
 */

/*
 *  关于函数设计规范：
 *    返回-1时不更改全局信号位
 *    返回0时为正常运行
 */

/*  串口输出log  */
#define UD_Serial_LOG      1
/* 电路板指示灯 */
#define UD_GPIO_LED_RUN		GPIOC
#define UD_PIN_LED_RUN 		GPIO_PIN_13
/* 控制 */
   //电路板大部分都是反向输出，所以统一定义ON/OFF
#define UD_ON              0
#define UD_OFF             1
   //原理图中这两个的注释是“机械手完成”
   //开始
#define UD_GPIO_START     	GPIOB
#define UD_PIN_START      	GPIO_PIN_10
   //停止
#define UD_GPIO_STOP      	GPIOB
#define UD_PIN_STOP       	GPIO_PIN_11
/*  气缸  */
   //关于气缸都是：负电平->启用气缸 、 正电平->关闭气缸
#define UD_CYL_ON          0
#define UD_CYL_OFF         1
/*  皮带  */
   //皮带控制
#define UD_BELT_ON         0
#define UD_BELT_OFF        1
#define UD_BELT2_SET(x)    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_14,(GPIO_PinState)x)
#define UD_BELT1_SET(x)    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_15,(GPIO_PinState)x)
//皮带1
#define UD_GPIO_BELT1     	GPIOB
	//传感器
#define UD_PIN_B1_SENSOR1	GPIO_PIN_0
#define UD_PIN_B1_SENSOR2	GPIO_PIN_1
#define UD_PIN_B1_SENSOR3	GPIO_PIN_2
#define UD_PIN_B1_SENSOR4	GPIO_PIN_3
	//气缸（cylinder->CYL）
#define UD_B1_SetCYL1(x)	HAL_GPIO_WritePin(GPIOB,GPIO_PIN_4,(GPIO_PinState)x)
#define UD_B1_SetCYL2(x)	HAL_GPIO_WritePin(GPIOB,GPIO_PIN_5,(GPIO_PinState)x)
#define UD_B1_SetCYL3(x)	HAL_GPIO_WritePin(GPIOB,GPIO_PIN_6,(GPIO_PinState)x)
#define UD_B1_SetCYL4(x)	HAL_GPIO_WritePin(GPIOB,GPIO_PIN_7,(GPIO_PinState)x)
//皮带2
#define UD_GPIO_BELT2     	GPIOA
	//传感器
#define UD_PIN_B2_SENSOR1	GPIO_PIN_4
#define UD_PIN_B2_SENSOR2	GPIO_PIN_5
#define UD_PIN_B2_SENSOR3	GPIO_PIN_6
#define UD_PIN_B2_SENSOR4	GPIO_PIN_7
	//气缸（cylinder->CYL）
#define UD_B2_SetCYL1(x)	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_0,(GPIO_PinState)x)
#define UD_B2_SetCYL2(x)	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_1,(GPIO_PinState)x)
#define UD_B2_SetCYL3(x)	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_2,(GPIO_PinState)x)
#define UD_B2_SetCYL4(x)	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_3,(GPIO_PinState)x)
/*  报警灯（Alarm->ALM）  */
   //反向电平，同气缸：负电平->开灯 、 正电平->关灯
#define UD_ALM_ON          0
#define UD_ALM_OFF         1
#define UD_ALM_RED(x)      HAL_GPIO_WritePin(GPIOB,GPIO_PIN_13,(GPIO_PinState)x)
#define UD_ALM_GREEN(x)    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_15,(GPIO_PinState)x)
#define UD_ALM_YELLOW(x)   HAL_GPIO_WritePin(GPIOB,GPIO_PIN_14,(GPIO_PinState)x)
#define UD_ALM_BEE(x)      HAL_GPIO_WritePin(GPIOB,GPIO_PIN_12,(GPIO_PinState)x)
/*  FAULT&JXS  */
   //低电平->低电平  高电平->高阻态
#define UD_JXS_SETLow()    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_9,GPIO_PIN_RESET)
#define UD_JXS_SETOpen()    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_9,GPIO_PIN_SET)
#define UD_GPIO_FAULT    GPIOB
#define UD_PIN_FAULT     GPIO_PIN_8

/*  CAN相关  */
#define UD_CAN_32ToPC   0x333
#define UD_CAN_PCTo32   0x111

/*  控制相关  */
#define UD_ERR_ReCheck     30 //s，每隔UD_ERR_ReCheck(s)重发一次错误报告
/*  线程控制相关  */
extern int8_t signtask_test;
extern int8_t sign_run;          //运行状态，1正常运行
extern int8_t sign_load;         //装载状态，0未装载完成 1完成装载
extern int8_t sign_belt1_state;  //两条传送带的状态
extern int8_t sign_belt2_state;


#endif
