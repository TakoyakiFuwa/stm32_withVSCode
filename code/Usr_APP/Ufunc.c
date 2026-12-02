#include "Ufunc.h"
/*  宏定义  */
#include "Udef.h"
/*  STM32库  */
#include "Ujxs.h"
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
#include "Ujxs.h"

// 0->填充还未开始/完成             
// 1->传送带流程完成                
// 2~6->机械手装料流程中
// 7->填充已完成，可以进行传送带流程
int8_t sign_load = 0;
/*  现在的装载情况，用于限位电机通知机械手  */
//由限位电机置位，机械手复位
//0->限位电机XY未准备好 1->当前位置就绪，机械手可以运行
int8_t sign_load_motorXY = 0; //限位电机XY是否运行到指定位置 0->还没到位 1->准备就绪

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
int8_t sign_load_belt1 = 0;     //同步用的信号量 0->未完成当前动作 1->完成IN 2->完成OUT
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
        while(sign_load!=1||sign_run!=1)
        {
            vTaskDelay(pdMS_TO_TICKS(50));
        }
		//传送带操作已结束，等待装料完成
		while(sign_load!=7)
		{
			vTaskDelay(pdMS_TO_TICKS(100));
		}	
        //本次装料结束，退出盒子后继续运行
		temp_sign = Ubelt1_Out();
		if(temp_sign!=0)
		{
            if(temp_sign!=-1)//如果是其他设备引起的异常退出(-1)，就不要置标志位了
    		{sign_run = 3;}
			continue;
		}
        //传送带同步
        sign_load_belt1 = 2;
        while(sign_load_belt2!=2)
        {
            vTaskDelay(pdMS_TO_TICKS(50));
        }
        sign_load_belt2 = 0;
    }
}
/**
  * @brief  传送带2线程（流程与传送带1完全一致）
  * @addition  流程为：
  *             调用Ubelt2_In，传送带启用，盒子到达位置后，sign_belt2_state至0，
  *				等待其他设备完成(等待sign_load标志位置1，表示装料完成)
  *				sign_load标志置0，调用Ubelt2_Out，退出盒子
  *				调用Ubelt2_In，进行新的循环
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
        while(sign_load!=1||sign_run!=1)
        {
            vTaskDelay(pdMS_TO_TICKS(50));
        }
		//传送带操作已结束，等待装料完成
		while(sign_load!=7)
		{
			vTaskDelay(pdMS_TO_TICKS(100));
        }
		//本次装料结束，退出盒子后继续运行
		temp_sign = Ubelt2_Out();
		if(temp_sign!=0)
		{
            if(temp_sign!=-1)//如果是其他设备引起的异常退出(-1)，就不要置标志位了
    		{sign_run = 3;}
			continue;
		}
        //传送带同步
        sign_load_belt2 = 2;
        while(sign_load_belt1!=2)
        {
            vTaskDelay(pdMS_TO_TICKS(50));
        }
        sign_load_belt1 = 0;
    }
}

/*  用于两个方向电机同步的变量  */
int8_t sign_load_motorX = 0;
int8_t sign_load_motorY = 0;
/**
  * @brief  X方向电机线程
  */
void Task_MotorX(void* pvParameters)
{
    //复位
    while(sign_run!=1){vTaskDelay(pdMS_TO_TICKS(50));}
    if(Motor_Reset(UM_ADDRX,UM_DIRX,0)!=0){sign_run=4;}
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
        if(Motor_SendCmd(UM_ADDRX, MOTOR_MODE_CONSTANT, UM_DIRX*UM_X[0])!=0)
        {
            sign_run=4;
            continue;
        }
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
            if(Motor_SendCmd(UM_ADDRX,MOTOR_MODE_CONSTANT,(UM_X[i-1]-UM_X[i-2])*UM_DIRX)!=0)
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
        if(Motor_Reset(UM_ADDRX,UM_DIRX,1)!=0){sign_run=4;}
        //两个电机同步
        sign_load_motorX = 1;
        while(sign_load_motorY!=1)
        {
            vTaskDelay(pdMS_TO_TICKS(50));
        }
        sign_load_motorY = 0;
    }
}
/**
  * @brief  Y方向电机线程
  */
void Task_MotorY(void* pvParameters)
{
    //复位
    while(sign_run!=1){vTaskDelay(pdMS_TO_TICKS(50));}
    if(Motor_Reset(UM_ADDRY,UM_DIRY,0)!=0){sign_run=4;}
    //电机同步
    sign_load_motorY = 1;
    while(sign_load_motorX!=1)
    {
        vTaskDelay(pdMS_TO_TICKS(50));
    }
    sign_load_motorX = 0;
    //主运行线程
    while(1)
    {
        vTaskDelay(pdMS_TO_TICKS(500));
        if(sign_run!=1)
        {
            continue;
        }
        //移动到点1
        if(Motor_SendCmd(UM_ADDRY, MOTOR_MODE_CONSTANT, (UM_Y[0])*UM_DIRY)!=0)
        {
            sign_run=4;
            continue;
        }
            //Y轴完成，通知Task_MotorX
        sign_load_motorY = 1;
        for(int i=2;i<=6;i++)
        {
            //等待机械手装料完成信号，同时通过sign_run判断是否在运行
            while(sign_load!=i||sign_run!=1)
            {
                vTaskDelay(pdMS_TO_TICKS(50));
            }
            sign_load_motorXY = 0;
            if(Motor_SendCmd(UM_ADDRY,MOTOR_MODE_CONSTANT,(UM_Y[i-1]-UM_Y[i-2])*UM_DIRY)!=0)
            {
                sign_run=4;
                break;
            }
                //Y轴完成，通知Task_MotorX
            sign_load_motorY = 1;
        }
        while(sign_load!=7||sign_run!=1)
        {
            vTaskDelay(pdMS_TO_TICKS(50));
        }
        //复位
        if(Motor_Reset(UM_ADDRY,UM_DIRY,1)!=0){sign_run=4;}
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
  * @brief  机械手
  */
void Task_JXS(void* pvParameters)
{
    while(1)
    {
        vTaskDelay(pdMS_TO_TICKS(50));
        //等待传送带完成
        while(sign_load!=1||sign_run!=1)//等待限位电机XY、传送带完成
        {
            vTaskDelay(pdMS_TO_TICKS(50));
        }
            //此时sign_load=1
        for(int i=0;i<6;i++)
        {
            //等待限位电机XY完成
            while(sign_load_motorXY!=1||sign_run!=1)
            {
                vTaskDelay(pdMS_TO_TICKS(50));
            }
            sign_load_motorXY = 0;
            //等待机械手到位
            uint8_t jxs_sign = UH_SIGN-1;
#ifdef DEBUG
            jxs_sign = UH_SIGN;
#endif
            while(sign_run!=1||jxs_sign!=UH_SIGN)
            {
                if(JXS_Get(&jxs_sign)!=0)
                {//机械手异常
                    sign_run = 5;
                }
                vTaskDelay(pdMS_TO_TICKS(50));
            }
#ifdef DEBUG
            vTaskDelay(pdMS_TO_TICKS(1000));
            U_Printf("Task_JXS:正在以DEBUG模式运行！sign_load[%d] \r\n",sign_load);
            sign_load++;
            continue;
#endif
            //控制吸管下落
            if(JXS_Set(UH_INDEX, VA_ON)!=0)
            {//机械手异常
                sign_run = 5;
                break;
            }
            sign_load++;
        }
        //循环结束，sign_load=7;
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
        U_Printf("程序退出，代码[%d]:",sign_run);
        switch(sign_run)
        {
            case 1:U_Printf("正常运行 \r\n");break;
            case 2:U_Printf("急停按钮控制 \r\n");break;
            case 3:U_Printf("传送带异常 \r\n");break;
            case 4:U_Printf("限位电机XY异常 \r\n");break;
            case 5:U_Printf("机械手异常 \r\n");break;
            default:U_Printf("异常退出代码 \r\n");
        }
        
        //根据sign_run对错误进行处理
		if(sign_run==3)
		{//传送带错误
            Err_Belt();
		}
        if(sign_run==4)
        {//限位XY步进电机错误
            Err_MotorXY();
        }
        if(sign_run==5)
        {//机械手异常
            Err_JXS();
        }
        //等待后续屏幕接口处理好了之后进行补充
		

        //等待sign_run恢复
        for(int i=0;i<UD_ERR_ReCheck*10;i++)
        {//每隔UD_ERR_ReCheck(s)尝试处理一次错误
            if(sign_run==1)
            {
                i=UD_ERR_ReCheck*10;
            }
			vTaskDelay(pdMS_TO_TICKS(100));
		}
	}
}
/**
  * @brief  一键开关
  */
void Task_Switch(void* pvParameters)
{
    while(1)
    {
        vTaskDelay(pdMS_TO_TICKS(100));
        if(HAL_GPIO_ReadPin(UD_GPIO_START, UD_PIN_START)==GPIO_PIN_RESET)
        {
            if(sign_run==2)
            {
                sign_run = 1;
            }
            vTaskDelay(pdMS_TO_TICKS(100));
            while(HAL_GPIO_ReadPin(UD_GPIO_START, UD_PIN_START)==GPIO_PIN_RESET)
            {
                vTaskDelay(pdMS_TO_TICKS(100));
            }
            vTaskDelay(pdMS_TO_TICKS(100));
        }
        if(HAL_GPIO_ReadPin(UD_GPIO_STOP, UD_PIN_STOP)==GPIO_PIN_RESET)
        {//不用去抖
            if(sign_run==1)
            {
                sign_run=2;
            }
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
