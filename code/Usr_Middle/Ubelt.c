#include "Ubelt.h"
/*  OS库  */
#include "FreeRTOS.h"
#include "task.h"
/*  底层驱动库  */
#include "Udef.h"
#include "Uinput.h"
/*  中间库  */
#include "Uprintf.h"

/*  流程：
 *	Ubelt_In函数：
 *  	最开始状态：传送带停止，传感器无输入，气缸无输出
 *		传送带运行：直到 盒子1到达传感器2 盒子2到达传感器1 -> 启用气缸1夹住盒子2
 *		盒子1到达位置：	关闭气缸1使盒子2继续，重复开关气缸3，以摆正盒子1
 *		盒子2到达位置：	重复开关气缸2，以摆正盒子2
 *		均到达位置：	启用气缸1限位之后的盒子3，关闭传送带
 *	Ubelt_Out函数：
 *		此时盒子已装满，处理退出程序
 *		传送带运行、关闭限位气缸、释放盒子1和盒子2，
 *		需要设置超时时间，时间过长需要报阻塞警报
 *	Ubelt2_In/Ubelt2_Out函数：
 *		流程与传送带1完全一致，只是把 传感器/气缸/皮带 换成皮带2的，
 *		节拍参数（Ub_xxx 宏）两条皮带共用，便于保持同一节奏
 */
/*	应用层调用方式：
 *	使用Ubelt_In函数，正常运行返回0后，在Ufunc.c中同时判断其他设备是否就位（Ufunc.c的函数还没开始写）
 *	所有设备就位后，继续运行，运行结束后
 *	使用Ubelt_Out函数，正常退出返回0后再调用Ubelt_In函数，实现循环
 */

#define Ub_Wait 	50		//ms->只是while循环里的时间片等待，数值越小，响应越快，但对MCU的开销越大
#define Ub_TimeOut	1000	//*Ub_Wait ms ->超时
#define Ub_Box		50		//*10ms->等待盒子到达指定位置（盒子到传感器后的延时）
#define Ub_ExitTimeOut	150	//*100ms->等待盒子退出工作区的时间，超时了报堵塞错误

#define Ub_CYL_TIMES	2		//重复开关气缸的次数
#define Ub_CYLOFFTIME	500		//重复开关气缸时，释放气缸的时间ms
#define Ub_CYLONTIME	500		//重复开关气缸时，启用气缸的时间ms
/**
  * @brief  传送带1运行逻辑
  * @param  void
  * @retval -1 强制退出
  *			0 正常工作
  *			1 运行中
  *			2 传感器异常或传送带上有盒子未清理、或存在阻塞
  *			3... 处理超时
  */
int8_t Ubelt1_In(void)
{
	//处理标志位
	sign_belt1_state = 1;
	uint16_t timeout = 0;
	//初始状态，所有相关内容清零
		//传送带停止	循环运行中不需要传送带停止
//	UD_BELT1_SET(UD_OFF);
		//传感器->这里不考虑1号传感器，因为在循环运行中可能有盒子3
	if(sign_b1_sen2!=0 || sign_b1_sen3!=0 || sign_b1_sen4!=0)
	{
		sign_belt1_state = 2;
		return 2; //传感器异常或传送带上有盒子未清理，或存在阻塞
	}
		//气缸复位
	UD_B1_SetCYL1(UD_OFF);
	UD_B1_SetCYL2(UD_OFF);
	UD_B1_SetCYL3(UD_OFF);
			//打开气缸4用于限位
	UD_B1_SetCYL4(UD_ON);


	#ifdef UD_Serial_LOG
		U_Printf("Belt1: 等待盒子1到达传感器2 \r\n");
	#endif
	//传送带运行
	UD_BELT1_SET(UD_ON);
		//盒子1到达传感器2 因为可能出现盒子1与盒子2距离较远的情况，不用判断盒子2是否到达传感器1
	timeout = 0;
	while(sign_b1_sen2!=1 && sign_b1_sen3!=1)
	{
//		U_Printf("Belt1:timeout[%d] \r\n",timeout);
		vTaskDelay(pdMS_TO_TICKS(Ub_Wait));
		if(sign_run!=1)
		{return -1;}
		if(timeout++>=Ub_TimeOut)
		{
			sign_belt1_state = 3;
			return 3;
		}
	}
		//启用气缸1夹住盒子2，此时盒子1继续前进，可实现盒子1与盒子2之间的分离
	UD_B1_SetCYL1(UD_ON);
		//延时一小段时间、或者等待盒子1到达指定位置
//	vTaskDelay(pdMS_TO_TICKS(10));	这里采用等待盒子1的方式，若要优化时间，解除注释后，把下面的while循环放在“关闭气缸1”之后
	timeout = 0;
	while(sign_b1_sen3!=1)
	{
		vTaskDelay(pdMS_TO_TICKS(Ub_Wait));
		if(sign_run!=1)
		{return -1;}
		if(timeout++>=Ub_TimeOut)
		{
			sign_belt1_state = 3;
			return 3;
		}
	}


	#ifdef UD_Serial_LOG
		U_Printf("Belt1: 等待盒子1到达指定位置 \r\n");
	#endif
	//盒子1到达传感器
		//关闭气缸1，使盒子2继续前进
	UD_B1_SetCYL1(UD_OFF);
		//这里考虑实现：盒子2离开传感器1后，启用气缸1阻止盒子3进入，担心会造成其他问题，这里先注释掉，后期有需要再启用
//	while(sign_b1_sen1==1)
//	{
//		vTaskDelay(pdMS_TO_TICKS(Ub_Wait));
//		if(sign_run!=1)
//		{return -1;}
//	}
//	UD_B1_SetCYL2(UD_ON);
		//延时一小段时间，确认盒子1已经到达指定位
	for(int i=0;i<10;i++)//500ms
	{		
		vTaskDelay(pdMS_TO_TICKS(Ub_Box));
		if(sign_run!=1)
		{return -1;}
	}
	UD_B1_SetCYL3(UD_ON);
		//多次使用气缸，使盒子摆正
	for(int i=0;i<Ub_CYL_TIMES;i++)
	{
		vTaskDelay(pdMS_TO_TICKS(Ub_CYLONTIME));
		UD_B1_SetCYL3(UD_OFF);
		vTaskDelay(pdMS_TO_TICKS(Ub_CYLOFFTIME));
		UD_B1_SetCYL3(UD_ON);
	}
	

	#ifdef UD_Serial_LOG
		U_Printf("Belt1: 等待盒子2到达指定位置 \r\n");
	#endif
	//等待盒子2到达位置
	timeout = 0;
	while(sign_b1_sen2!=1)
	{
		vTaskDelay(pdMS_TO_TICKS(Ub_Wait));
		if(sign_run!=1)
		{return -1;}
		if(timeout++>=Ub_TimeOut)
		{
			sign_belt1_state = 3;
			return 3;
		}
	}
		//延时等待
	for(int i=0;i<10;i++)//500ms
	{		
		vTaskDelay(pdMS_TO_TICKS(Ub_Box));
		if(sign_run!=1)
		{return -1;}
	}
	UD_B1_SetCYL2(UD_ON);
		//重复开关气缸
	for(int i=0;i<Ub_CYL_TIMES;i++)
	{
		vTaskDelay(pdMS_TO_TICKS(Ub_CYLONTIME));
		UD_B1_SetCYL2(UD_OFF);
		vTaskDelay(pdMS_TO_TICKS(Ub_CYLOFFTIME));
		UD_B1_SetCYL2(UD_ON);
	}


	#ifdef UD_Serial_LOG
		U_Printf("Belt1: 进入流程结束 \r\n");
	#endif
	//进入流程结束，关闭传送带，用气缸1限位盒子3
	UD_B1_SetCYL1(UD_ON);
	UD_BELT1_SET(UD_OFF);

	//正常运行结束退出
	sign_belt1_state = 0;
	return 0;
}
/**
  * @brief  传送带1退出盒子的逻辑
  * @param  void
  * @retval -1 强制退出
  *			0 正常退出，可以开启新的循环（但是此时sign_belt为4，表示需要开启新的循环）
  *			1 运行中
  *			2 传感器异常或存在阻塞
  */
int8_t Ubelt1_Out(void)
{
	sign_belt1_state = 1;
	//释放限位气缸2、3、4，启用传送带
	UD_B1_SetCYL2(UD_OFF);
	UD_B1_SetCYL3(UD_OFF);
	UD_B1_SetCYL4(UD_OFF);
	UD_BELT1_SET(UD_ON);
	#ifdef UD_Serial_LOG
		U_Printf("Belt1: 等待盒子1与盒子2离开填充区 \r\n");
	#endif
	//等待盒子1和盒子2出去
	uint16_t time_out_sign = 0;
	while(sign_b1_sen2==1 || sign_b1_sen3==1 || sign_b1_sen4==1)
	{
		++time_out_sign;
		if(time_out_sign>=Ub_ExitTimeOut)
		{
			sign_belt1_state = 2;
			return 2;
		}
		vTaskDelay(pdMS_TO_TICKS(100));
		if(sign_run!=1)
		{return -1;}
	}
	#ifdef UD_Serial_LOG
		U_Printf("Belt1: 一个流程结束，即将开始下一个流程 \r\n");
	#endif
	//退出，此时盒子1和盒子2已离开，传送带仍然运行，盒子3被气缸1限位
	sign_belt1_state = 4;
	return 0;
}








/*  以下是传送带2的逻辑，与传送带1的逻辑完全相同  */









/**
  * @brief  传送带2运行逻辑（流程与传送带1完全一致）
  * @param  void
  * @retval -1 强制退出
  *			0 正常工作
  *			1 运行中
  *			2 传感器异常或传送带上有盒子未清理、或存在阻塞
  *			3 处理超时
  */
int8_t Ubelt2_In(void)
{
	//处理标志位
	sign_belt2_state = 1;
	uint16_t timeout = 0;
	//初始状态，所有相关内容清零
		//传送带停止	循环运行中不需要传送带停止
//	UD_BELT2_SET(UD_OFF);
		//传感器->这里不考虑1号传感器，因为在循环运行中可能有盒子3
	if(sign_b2_sen2!=0 || sign_b2_sen3!=0 || sign_b2_sen4!=0)
	{
		sign_belt2_state = 2;
		return 2; //传感器异常或传送带上有盒子未清理，或存在阻塞
	}
		//气缸复位
	UD_B2_SetCYL1(UD_OFF);
	UD_B2_SetCYL2(UD_OFF);
	UD_B2_SetCYL3(UD_OFF);
			//打开气缸4用于限位
	UD_B2_SetCYL4(UD_ON);

	//传送带运行
	UD_BELT2_SET(UD_ON);
		//盒子1到达传感器2 因为可能出现盒子1与盒子2距离较远的情况，不用判断盒子2是否到达传感器1
	timeout = 0;
	while(sign_b2_sen2!=1 && sign_b2_sen3!=1)
	{
		vTaskDelay(pdMS_TO_TICKS(Ub_Wait));
		if(sign_run!=1)
		{return -1;}
		if(timeout++>=Ub_TimeOut)
		{
			sign_belt2_state = 3;
			return 3;
		}
	}
		//启用气缸1夹住盒子2，此时盒子1继续前进，可实现盒子1与盒子2之间的分离
	UD_B2_SetCYL1(UD_ON);
	timeout = 0;
	while(sign_b2_sen3!=1)
	{
		vTaskDelay(pdMS_TO_TICKS(Ub_Wait));
		if(sign_run!=1)
		{return -1;}
		if(timeout++>=Ub_TimeOut)
		{
			sign_belt2_state = 3;
			return 3;
		}
	}

	//盒子1到达传感器
		//关闭气缸1，使盒子2继续前进
	UD_B2_SetCYL1(UD_OFF);
		//延时一小段时间，确认盒子1已经到达指定位
	for(int i=0;i<10;i++)//500ms
	{		
		vTaskDelay(pdMS_TO_TICKS(Ub_Box));
		if(sign_run!=1)
		{return -1;}
	}
	UD_B2_SetCYL3(UD_ON);
		//多次使用气缸，使盒子摆正
	for(int i=0;i<Ub_CYL_TIMES;i++)
	{
		vTaskDelay(pdMS_TO_TICKS(Ub_CYLONTIME));
		UD_B2_SetCYL3(UD_OFF);
		vTaskDelay(pdMS_TO_TICKS(Ub_CYLOFFTIME));
		UD_B2_SetCYL3(UD_ON);
	}

	//等待盒子2到达位置
	timeout = 0;
	while(sign_b2_sen2!=1)
	{
		vTaskDelay(pdMS_TO_TICKS(Ub_Wait));
		if(sign_run!=1)
		{return -1;}
		if(timeout++>=Ub_TimeOut)
		{
			sign_belt2_state = 3;
			return 3;
		}
	}
		//延时等待
	for(int i=0;i<10;i++)//500ms
	{		
		vTaskDelay(pdMS_TO_TICKS(Ub_Box));
		if(sign_run!=1)
		{return -1;}
	}
	UD_B2_SetCYL2(UD_ON);
		//重复开关气缸
	for(int i=0;i<Ub_CYL_TIMES;i++)
	{
		vTaskDelay(pdMS_TO_TICKS(Ub_CYLONTIME));
		UD_B2_SetCYL2(UD_OFF);
		vTaskDelay(pdMS_TO_TICKS(Ub_CYLOFFTIME));
		UD_B2_SetCYL2(UD_ON);
	}

	//进入流程结束，关闭传送带，用气缸1限位盒子3
	UD_B2_SetCYL1(UD_ON);
	UD_BELT2_SET(UD_OFF);

	//正常运行结束退出
	sign_belt2_state = 0;
	return 0;
}
/**
  * @brief  传送带2退出盒子的逻辑（流程与传送带1完全一致）
  * @param  void
  * @retval -1 强制退出
  *			0 正常退出，可以开启新的循环（但是此时sign_belt为4，表示需要开启新的循环）
  *			1 运行中
  *			2 传感器异常或存在阻塞
  */
int8_t Ubelt2_Out(void)
{
	sign_belt2_state = 1;
	//释放限位气缸2、3、4，启用传送带
	UD_B2_SetCYL2(UD_OFF);
	UD_B2_SetCYL3(UD_OFF);
	UD_B2_SetCYL4(UD_OFF);
	UD_BELT2_SET(UD_ON);
	//等待盒子1和盒子2出去
	uint16_t time_out_sign = 0;
	while(sign_b2_sen2==1 || sign_b2_sen3==1 || sign_b2_sen4==1)
	{
		++time_out_sign;
		if(time_out_sign>=Ub_ExitTimeOut)
		{
			sign_belt2_state = 2;
			return 2;
		}
		vTaskDelay(pdMS_TO_TICKS(100));
		if(sign_run!=1)
		{return -1;}
	}
	//退出，此时盒子1和盒子2已离开，传送带仍然运行，盒子3被气缸1限位
	sign_belt2_state = 4;
	return 0;
}


