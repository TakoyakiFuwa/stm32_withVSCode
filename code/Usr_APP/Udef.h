#ifndef __UDEF_H__
#define __UDEF_H__
#include "stm32f1xx_hal.h"

/*
 *       功能控制
 */

/*  串口输出log  */
#define UD_Serial_LOG      1





/*
 *       软件参数
 */

/*  传送带  */
#define Ub_Wait 	      50		//ms->只是while循环里的时间片等待，数值越小，响应越快，但对MCU的开销越大
#define Ub_TimeOut	   1000	//*Ub_Wait ms ->超时
#define Ub_Box		      1		//*10ms->等待盒子到达指定位置（盒子到传感器后的延时）
#define Ub_ExitTimeOut	15	   //s(秒)->等待盒子退出工作区的时间，超时了报堵塞错误
#define Ub_CYL_TIMES	   2		//重复开关气缸的次数
#define Ub_CYLOFFTIME	500	//重复开关气缸时，释放气缸的时间ms
#define Ub_CYLONTIME	   500	//重复开关气缸时，启用气缸的时间ms

/*  电机  */
extern int8_t sign_motor_state;
#define UM_TIMEOUT      10 //s，过UM_TIMEOUT(s)后未完成指令视作超时进入错误状态
#define UM_ADDRX        0x0E
#define UM_ADDRY        0x04
#define UM_LIGHT_COVERED   1  //光电管发送1时为到达位置
extern int16_t UM_X[];
extern int16_t UM_Y[];

/*  机械手  */
#define UH_ADDR      0x01

/*  报错间隔  */
#define UD_ERR_ReCheck     30 //s，每隔UD_ERR_ReCheck(s)重发一次错误报告




/*  电机控制参数  */
#define UMI_SPEED_INITIAL     240		//初速度 
#define UMI_SPEED_MAX         720		//最大速度	
#define UMI_SPEED_CONSTANT    300		//匀速
#define UMI_SPEED_RESET		   30		//复位速度
#define UMI_SPEED_ACC		   200		//加速度
#define UMI_RESET_STEP		   60		//复位限制步数
#define UMI_OVERLIGHT		   0		//限制是否超过光开关 0/1:复位限制  2运行超过光开关
#define UMI_PRESCALER		   10		//电机细分
//#define UMI_GROUPADDR		   --		//组地址
#define UMI_SOFT_EN			   1		//软件使能位	0-不使能，1-使能
#define UMI_STOPMODE		      1		//减速模式		0-急停，1-减速停止（根据运行模式）
//#define ------					//功能位/高低电平
#define UMI_RESET_MAXSPEED	   60		//电机快速复位最大速度
//#define ------					//电机组中编号



/*
 *       线程栈大小（单位：字，1字 = 4 字节，即 usStackDepth）
 *       取值依据：-O0 编译后 .su 文件里实测的最深调用链（已含FreeRTOS切换时
 *                 压在栈上的64字节上下文），再留 1.5 倍左右的余量
 *       注意：所有线程栈 + TCB 都从 configTOTAL_HEAP_SIZE(8192字节)里分配，
 *             当前全部线程（含两条传送带、两个电机）约 6.1KB，剩余约 2KB，
 *             所以改大某个线程栈时要同步确认堆还够用
 */
#define UD_STACK_START      128   //384字节，实测约200字节：创建其他线程后删除自身
#define UD_STACK_RUN        64   //256字节，实测约152字节：指示灯闪烁
#define UD_STACK_CMD        96   //384字节，实测约248字节：串口指令解析 + U_Printf
#define UD_STACK_TEST       64   //256字节，实测约168字节：测试线程（目前只延时）
#define UD_STACK_INPUT_LOG  96   //384字节，实测约248字节：信号变化经串口输出
#define UD_STACK_INPUT      64   //256字节，实测约152字节：轮询GPIO输入
#define UD_STACK_BELT       128  //512字节，实测约288字节：传送带流程 + U_Printf
#define UD_STACK_MOTOR      128  //512字节，实测约288字节：电机流程 + Motor_Reset/SendCmd 嵌套 + U_Printf
#define UD_STACK_ERROR      96   //384字节，实测约256字节：错误处理，内部嵌套调用U_Printf





/*
 *       线程间的信号量
 */

/*  线程控制  */
extern int8_t signtask_test;     //仅控制Input信号通过串口LOG
extern int8_t sign_run;          //运行状态，1正常运行
extern int8_t sign_load;         //装载状态，0未装载完成 1~6当前装载的数量 7完成装载
extern int8_t sign_belt1_state;  //两条传送带的状态
extern int8_t sign_belt2_state;





/*
 *       电路板GPIO接口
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


#endif
