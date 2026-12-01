#include "Ufunc.h"
/*  宏定义  */
#include "Udef.h"
/*  STM32库  */
#include "projdefs.h"
#include "stm32f1xx_hal_gpio.h"
#include "stm32f1xx_hal_uart.h"
#include "stm32f1xx_hal_can.h"
/*  OS库  */
#include "FreeRTOS.h"
#include "task.h"
/*  底层驱动库  */
#include "Ucan.h"
#include "Uinput.h"
/*  中间层  */
#include "Uprintf.h"    //串口输出
#include "Ubelt.h"      //传送带控制
#include "Uerror.h"     //错误处理
#include "Umotor.h"     //电机控制

/**
  * @brief  指示灯(Heart)线程
  */
void Task_Run(void* pvParameters)
{
    while(1)
    {
        
        vTaskDelay(pdMS_TO_TICKS(700));
        HAL_GPIO_WritePin(UD_GPIO_LED_RUN,UD_PIN_LED_RUN,GPIO_PIN_SET);
        vTaskDelay(pdMS_TO_TICKS(300));
        HAL_GPIO_WritePin(UD_GPIO_LED_RUN,UD_PIN_LED_RUN,GPIO_PIN_RESET);
        
    }
}
/**
  * @brief  传送带线程
  * @addition  流程为：
  *             调用Ubelt_In，传送带启用，盒子到达位置后，sign_belt1/2_state至0，
  *				等待其他设备完成(等待sign_load标志位置1，表示装料完成)
  *				sign_load标志置0，调用Ubelt_Out，退出盒子
  *				调用Ubelt_In，进行新的循环
  */
int8_t sign_load_belt1 = 0;
int8_t sign_load_belt2 = 0;
void Task_Belt1(void* pvParameters)
{
	int8_t temp_sign = 0;
    while(1)
    {
        vTaskDelay(pdMS_TO_TICKS(100));
        if(sign_run!=1)
        {
            continue;
        }
		//将盒子放到需要处理的地方
		temp_sign = Ubelt1_In();
		if(temp_sign!=0)
		{
            if(temp_sign!=-1)//如果是其他设备引起的异常退出(-1)，就不要置标志位了
    		{sign_run = 3;}
			continue;
		}
            //置标志位->两个传送带都准备好后，sign_load置1表示传送带准备就绪
        sign_load_belt1 = 1;
        if(sign_load_belt1==1&&sign_load_belt2==1)
        {
            sign_load = 1;
            sign_load_belt1 = 0;
            sign_load_belt2 = 0;
        }
		//传送带操作已结束，等待装料完成
		while(sign_load!=7)
		{
			vTaskDelay(pdMS_TO_TICKS(100));
		}	
            //标志位处理
        sign_load_belt1 = 1;
        if(sign_load_belt1==1&&sign_load_belt2==1)//两条传送带同时退出才清理标志位
        {
            sign_load = 0;
            sign_load_belt1 = 0;
            sign_load_belt2 = 0;
        }
        //本次装料结束，退出盒子后继续运行
		temp_sign = Ubelt1_Out();
		if(temp_sign!=0)
		{
            if(temp_sign!=-1)//如果是其他设备引起的异常退出(-1)，就不要置标志位了
    		{sign_run = 3;}
			continue;
		}
    }
}
/**
  * @brief  传送带2线程（流程与传送带1完全一致）
  * @addition  流程为：
  *             调用Ubelt2_In，传送带启用，盒子到达位置后，sign_belt2_state至0，
  *				等待其他设备完成(等待sign_load标志位置1，表示装料完成)
  *				sign_load标志置0，调用Ubelt2_Out，退出盒子
  *				调用Ubelt2_In，进行新的循环
  *				注意：sign_load 目前两条传送带共用，若两套装料设备是独立的，
  *				      需要拆成 sign_load1 / sign_load2，否则会互相抢信号
  */
void Task_Belt2(void* pvParameters)
{
	int8_t temp_sign = 0;
    while(1)
    {
        vTaskDelay(pdMS_TO_TICKS(100));
        if(sign_run!=1)
        {
            continue;
        }
		//将盒子放到需要处理的地方
		temp_sign = Ubelt2_In();
		if(temp_sign!=0)//-1->sign_run异常，可能是其他设备异常导致的退出
		{//2 阻塞 / 3 超时：本轮作废，不能继续往下走到"等装料"
            if(temp_sign!=-1)//如果是其他设备引起的异常退出(-1)，就不要置标志位了
			{sign_run = 3;}
			continue;
		}
          //置标志位->两个传送带都准备好后，sign_load置1表示传送带准备就绪
        sign_load_belt2 = 1;
        if(sign_load_belt1==1&&sign_load_belt2==1)
        {
            sign_load = 1;
            sign_load_belt1 = 0;
            sign_load_belt2 = 0;
        }
		//传送带操作已结束，等待装料完成
		while(sign_load!=7)
		{
			vTaskDelay(pdMS_TO_TICKS(100));
		}
            //标志位处理
        sign_load_belt2 = 1;
        if(sign_load_belt1==1&&sign_load_belt2==1)//两条传送带同时退出才清理标志位
        {
            sign_load = 0;
            sign_load_belt1 = 0;
            sign_load_belt2 = 0;
        }
		//本次装料结束，退出盒子后继续运行
		temp_sign = Ubelt2_Out();
		if(temp_sign!=0)
		{
            if(temp_sign!=-1)//如果是其他设备引起的异常退出(-1)，就不要置标志位了
    		{sign_run = 3;}
			continue;
		}
    }
}

int8_t sign_load_motorX = 0;
int8_t sign_load_motorY = 0;
int8_t sign_load_motorXY = 0;
void Task_MotorX(void* pvParameters)
{
    //复位
    if(sign_run==1)
    {
        if(Motor_Reset(UM_ADDRX)!=0){sign_run=4;}
    }
    //电机同步
    sign_load_motorX = 1;
    while(sign_load_motorY!=1)
    {
        vTaskDelay(pdMS_TO_TICKS(50));
    }
    sign_load_motorY = 0;
    //主要运行线程
    while(1)
    {
        vTaskDelay(pdMS_TO_TICKS(500));
        if(sign_run!=1)
        {
            continue;
        }
        //移动到点1
        Motor_SendCmd(UM_ADDRX, MOTOR_MODE_CONSTANT, UM_X[0]);
            //等待Y轴完成后置标志位
        while(sign_load_motorY==0)
        {
            vTaskDelay(pdMS_TO_TICKS(50));
        }
        sign_load_motorY = 0;
        sign_load_motorXY = 1;//通知机械手，限位电机准备就绪
        for(int i=2;i<=6;i++)
        {
            //等待机械手装料完成信号，同时通过sign_run判断是否在运行
            while(sign_load!=i||sign_run!=1)
            {
                vTaskDelay(pdMS_TO_TICKS(50));
            }
            sign_load_motorXY = 0;
            if(Motor_SendCmd(UM_ADDRX,MOTOR_MODE_CONSTANT,UM_X[i-1]-UM_X[i-2])!=0)
            {//电机通信异常
                sign_run = 4;
                break;
            }
                //等待Y轴完成后置标志位
            while(sign_load_motorY==0||sign_run!=1)
            {
                vTaskDelay(pdMS_TO_TICKS(50));
            }
            sign_load_motorY = 0;
            sign_load_motorXY = 1;
        }
        while(sign_load!=7||sign_run!=1)
        {
            vTaskDelay(pdMS_TO_TICKS(50));
        }
        if(Motor_Reset(UM_ADDRX)!=0){sign_run=4;}
        //两个电机同步
        sign_load_motorX = 1;
        while(sign_load_motorY!=1)
        {
            vTaskDelay(pdMS_TO_TICKS(50));
        }
        sign_load_motorY = 0;
    }
}
void Task_MotorY(void* pvParameters)
{
    //复位
    if(sign_run==1)
    {
        if(Motor_Reset(UM_ADDRY)!=0){sign_run=4;}
    }
    //电机同步
    sign_load_motorY = 1;
    while(sign_load_motorX!=1)
    {
        vTaskDelay(pdMS_TO_TICKS(50));
    }
    sign_load_motorX = 0;
    while(1)
    {
        vTaskDelay(pdMS_TO_TICKS(500));
        if(sign_run!=1)
        {
            continue;
        }
        //移动到点1
        Motor_SendCmd(UM_ADDRY, MOTOR_MODE_CONSTANT, UM_Y[0]);
            //Y轴完成
        sign_load_motorY = 1;
        for(int i=2;i<=6;i++)
        {
            //等待机械手装料完成信号，同时通过sign_run判断是否在运行
            while(sign_load!=i||sign_run!=1)
            {
                vTaskDelay(pdMS_TO_TICKS(50));
            }
            sign_load_motorXY = 0;
            if(Motor_SendCmd(UM_ADDRY,MOTOR_MODE_CONSTANT,UM_Y[i-1]-UM_Y[i-2])!=0)
            {
                sign_run=4;
                break;
            }
                //等待Y轴完成
            sign_load_motorY = 1;
        }
        while(sign_load!=7||sign_run!=1)
        {
            vTaskDelay(pdMS_TO_TICKS(50));
        }
        //复位
        if(Motor_Reset(UM_ADDRY)!=0){sign_run=4;}
        //电机同步
        sign_load_motorY = 1;
        while(sign_load_motorX!=1)
        {
            vTaskDelay(pdMS_TO_TICKS(50));
        }
        sign_load_motorX = 0;
    }
}
/**
  * @brief  错误处理，待进一步填充
  */
void Task_Error(void* pvParameters)
{
	while(1)
	{
		vTaskDelay(pdMS_TO_TICKS(50));
		if(sign_run==1)
		{//没有故障，继续运行
			continue;
		}
		//出现故障，先停传送带
		UD_BELT1_SET(UD_OFF);
		UD_BELT2_SET(UD_OFF);
            //串口输出日志
        U_Printf("异常退出，代码[%d]:",sign_run);
        switch(sign_run)
        {
            case 1:U_Printf("正常运行 \r\n");break;
            case 2:U_Printf("急停按钮控制 \r\n");break;
            case 3:U_Printf("传送带异常 \r\n");break;
            default:U_Printf("异常退出代码 \r\n");
        }
        //根据sign_run对错误进行处理
		if(sign_run==3)
		{
            //传送带错误接口
            Err_Belt();
			//检查sign_belt_state的状态，然后将信息显示到屏幕，并提供"重启接口"
			//HAL_NVIC_SystemReset();
			
		}
        //等待后续屏幕接口处理好了之后进行补充
		
        //等待sign_run恢复
        for(int i=0;i<UD_ERR_ReCheck*10;i++)
        {//每隔10s尝试处理一次错误
            if(sign_run==1)
            {
                i=UD_ERR_ReCheck*10;
            }
			vTaskDelay(pdMS_TO_TICKS(100));
		}
	}
}
/**
  * @brief  测试线程
  */
void Task_Test(void* pvParameters)
{
    while(1)
    {
        //延时
        vTaskDelay(pdMS_TO_TICKS(1000));
        
    }
}
