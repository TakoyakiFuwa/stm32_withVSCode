#ifndef __UDEF_H__
#define __UDEF_H__
#include "stm32f1xx_hal.h"

/*
 *       功能控制
 */
/*  Debug  */
#define DEBUG              1
/*  串口输出log  */
#define UD_Serial_LOG      1
/*  串口指示输入信号  */
#define signtask_test      0     //将电路板接收到的输入信号都通过串口打印出来
/*  报错间隔  */
extern uint8_t UD_ERR_ReCheck;    //s，每隔UD_ERR_ReCheck(s)重发一次错误报告

/*
 *       线程间的信号量
 */
/*  线程控制  */
   //信号量
extern int8_t sign_run;          //运行状态，1正常运行
   //状态量
extern int8_t sign_belt1_state;  //两条传送带的状态 0正常
extern int8_t sign_belt2_state;
extern int8_t sign_motor_state;  //电机的状态 0正常
extern uint8_t err_motor_addr;   //异常电机的地址
extern int8_t sign_jxs_state;    //机械手状态 0正常

/*
 *       地址
 */
/*  电机  */
extern uint32_t UM_ADDRY;     //限位电机XY的CAN地址
extern uint32_t UM_ADDRX;        
extern int8_t UM_DIRX;        //方向修正
extern int8_t UM_DIRY;    
/*  机械手  */
extern uint32_t UH_ADDR;      //与机械手电路板交互的CAN地址

/*
 *       软件参数
 */
/*  传送带  */
#define Ub_Wait 	      10		//ms->只是while循环里的时间片等待，数值越小，响应越快，但对MCU的开销越大
#define Ub_TimeOut	   5000	//*Ub_Wait ms ->超时
#define Ub_Box		      1		//*10ms->等待盒子到达指定位置（盒子到传感器后的延时）
#define Ub_ExitTimeOut	25	   //s(秒)->等待盒子退出工作区的时间，超时了报堵塞错误
#define Ub_CYL_TIMES	   2		//重复开关气缸的次数
#define Ub_CYLOFFTIME	500	//重复开关气缸时，释放气缸的时间ms
#define Ub_CYLONTIME	   500	//重复开关气缸时，启用气缸的时间ms
/*  电机  */
#define UM_TIMEOUT      10    //s，过UM_TIMEOUT(s)后未完成指令视作超时进入错误状态
#define UM_LIGHT_COVERED   1  //光电管发送UM_LIGHT_COVERED时为到达位置
extern int16_t UM_X[];        //限位电机XY的6次指定位置
extern int16_t UM_Y[];
/*  机械手  */
#define UH_INDEX        1     //控制吸管下落的序号
#define UH_SIGN         0xFF  //“准备好”状态时的JXS_GET()返回值

/*
 *    电机参数
 */
/*  电机控制参数  */
//驱动指令表没写单位，默认使用mm了
#define UMI_SPEED_INITIAL     10 	//初速度 
#define UMI_SPEED_MAX         100	//最大速度	
extern uint16_t UMI_SPEED_CONSTANT; 	//匀速
#define UMI_SPEED_RESET		   20 	//复位速度
#define UMI_SPEED_ACC		   10 	//加速度
#define UMI_RESET_STEP		   600	//复位限制步数
extern int16_t UM_RESET_DLENGTH;    //电机复位每次尝试的距离
#define UMI_OVERLIGHT		   2		//限制是否超过光开关 0/1:复位限制  2运行超过光开关
extern int16_t UMI_PRESCALER; 		//电机细分
extern int16_t UMI_STEPLENGTH;      //um，即*0.001mm，电机步距
extern int16_t UMI_STEP_ANGLE;      //*0.1°，即1.8°，步距角
#define UMI_ROLLLENGTH        (((3600/UMI_STEP_ANGLE)*UMI_STEPLENGTH)/1000)   //电机圈距=(360/步距角)*步距,(mm)
//#define UMI_GROUPADDR		   --		//组地址
#define UMI_SOFT_EN			   1		//软件使能位	0-不使能，1-使能
#define UMI_STOPMODE		      1		//减速模式		0-急停，1-减速停止（根据运行模式）
//#define ------					//功能位/高低电平
#define UMI_RESET_MAXSPEED	   60		//电机快速复位最大速度
//#define ------					//电机组中编号

/*
 *       电路板引脚映射
 */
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
/*  皮带  */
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
#define UD_ALM_RED(x)      HAL_GPIO_WritePin(GPIOB,GPIO_PIN_13,(GPIO_PinState)x)
#define UD_ALM_GREEN(x)    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_15,(GPIO_PinState)x)
#define UD_ALM_YELLOW(x)   HAL_GPIO_WritePin(GPIOB,GPIO_PIN_14,(GPIO_PinState)x)
#define UD_ALM_BEE(x)      HAL_GPIO_WritePin(GPIOB,GPIO_PIN_12,(GPIO_PinState)x)
/*  FAULT&JXS  */
      //FAULT和JXS在电路板中不被启用
//   //低电平->低电平  高电平->高阻态
//#define UD_JXS_SETLow()    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_9,GPIO_PIN_RESET)
//#define UD_JXS_SETOpen()    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_9,GPIO_PIN_SET)
//#define UD_GPIO_FAULT    GPIOB
//#define UD_PIN_FAULT     GPIO_PIN_8


#endif
