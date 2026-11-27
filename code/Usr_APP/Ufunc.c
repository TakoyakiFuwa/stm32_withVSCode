#include "Ufunc.h"
/*  宏定义  */
#include "Udef.h"
/*  STM32库  */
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
		//传送带操作已结束，等待装料完成
		while(sign_load!=1)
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
		//传送带操作已结束，等待装料完成
		while(sign_load!=1)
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
#ifdef UD_Serial_LOG
        U_Printf("异常退出，代码[%d]:",sign_run);
        switch(sign_run)
        {
            case 1:U_Printf("正常运行 \r\n");break;
            case 2:U_Printf("急停按钮控制 \r\n");break;
            case 3:U_Printf("传送带异常 \r\n");break;
            default:U_Printf("异常退出代码 \r\n");
        }
#endif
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
  * @brief  控制电平初始化（全部禁用）
  */
void Init_Output(void)
{
    //传送带自身
    UD_BELT1_SET(UD_OFF);
    UD_BELT2_SET(UD_OFF);
    //传送带气缸
        //传送带1
    UD_B1_SetCYL1(UD_CYL_OFF);
    UD_B1_SetCYL2(UD_CYL_OFF);
    UD_B1_SetCYL3(UD_CYL_OFF);
    UD_B1_SetCYL4(UD_CYL_OFF);
        //传送带2
    UD_B2_SetCYL1(UD_CYL_OFF);
    UD_B2_SetCYL2(UD_CYL_OFF);
    UD_B2_SetCYL3(UD_CYL_OFF);
    UD_B2_SetCYL4(UD_CYL_OFF);
    //指示灯
    UD_ALM_RED(UD_OFF);
    UD_ALM_GREEN(UD_OFF);
    UD_ALM_YELLOW(UD_OFF);
    UD_ALM_BEE(UD_OFF);
	//JXS
	UD_JXS_SETLow();
}
/**
  * @brief  测试线程
  */
void Task_Test(void* pvParameters)
{
//    static uint32_t cnt = 0;
    while(1)
    {
        //延时1s
        vTaskDelay(pdMS_TO_TICKS(300));
        if(signtask_test!=1)
        {
            continue;
        }
        if(sign_start==1)
        {
            U_Printf("收到START信号 \r\n");
        }
        if(sign_stop==1)
        {
            U_Printf("收到STOP信号 \r\n");
        }
        if(sign_b1_sen1==1){U_Printf("信号: 传送带1_传感器1 \r\n");}
        if(sign_b1_sen2==1){U_Printf("信号: 传送带1_传感器2 \r\n");}
        if(sign_b1_sen3==1){U_Printf("信号: 传送带1_传感器3 \r\n");}
        if(sign_b1_sen4==1){U_Printf("信号: 传送带1_传感器4 \r\n");}
        if(sign_b2_sen1==1){U_Printf("信号: 传送带2_传感器1 \r\n");}
        if(sign_b2_sen2==1){U_Printf("信号: 传送带2_传感器2 \r\n");}
        if(sign_b2_sen3==1){U_Printf("信号: 传送带2_传感器3 \r\n");}
        if(sign_b2_sen4==1){U_Printf("信号: 传送带2_传感器4 \r\n");}
        if(sign_fault==1){U_Printf("信号：fault \r\n");}
    }
}
