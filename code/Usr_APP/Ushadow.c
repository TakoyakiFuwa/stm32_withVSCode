#include "Ushadow.h"
/*  STM32库  */
#include "projdefs.h"
#include "stm32f1xx_hal_cortex.h"
#include "stm32f1xx_hal_gpio.h"
#include "stm32f1xx_hal_uart.h"
/*  OS库  */
#include "FreeRTOS.h"
#include "task.h"
/*  宏定义  */
#include "Udef.h"
/*  底层驱动  */
#include "Uprintf.h"
#include "Ucan.h"
#include "Uinput.h"
/*  具体操作函数  */
#include "Ufunc.h"

/**
  * @brief  初始化
  */
void USR_Init(void)
{
    //串口 RX
    U_RxStart();
    //输出用的电平初始化
    Init_Output();
}
/**
  * @brief  创建其他线程的线程 
  */
void Start_Task(void* pvParameters)
{
    //指示灯，用于闪烁
    xTaskCreate(Task_Run,"Task_RUN",16,NULL,tskIDLE_PRIORITY+2,NULL);
    //监听串口收到的指令
    xTaskCreate(Task_Cmd,"Cmd",128,NULL,tskIDLE_PRIORITY+2,NULL);
    //用于测试的线程
    xTaskCreate(Task_Test,"Test",64,NULL,tskIDLE_PRIORITY+2,NULL);
    //通过串口输出读取到的信号信息
#ifdef UD_Serial_LOG
    xTaskCreate(Task_Input_SerialLog,"Input_SerialLog",64,NULL,tskIDLE_PRIORITY+2,NULL);
#endif
    //信号输入
    xTaskCreate(Task_Input,"Input",32,NULL,tskIDLE_PRIORITY+4,NULL);
    //传送带1流程
    xTaskCreate(Task_Belt1,"Belt1",128,NULL,tskIDLE_PRIORITY+3,NULL);
    //传送带2流程
    xTaskCreate(Task_Belt2,"Belt2",128,NULL,tskIDLE_PRIORITY+3,NULL);
    //错误处理
    xTaskCreate(Task_Error,"Error",128,NULL,tskIDLE_PRIORITY+5,NULL);
    //监听从CAN收到的指令
//   xTaskCreate(Task_CAN,"CAN",128,NULL,tskIDLE_PRIORITY+2,NULL);
    //每UD_DELAY_CAN_MOTOR_INFOR毫秒通过CAN发送自身电机状态
//    xTaskCreate(Task_CAN_SendSpeed,"CAN_SendSpeed",128,NULL,tskIDLE_PRIORITY+2,NULL);
    
    //删除自身线程
    vTaskDelete(NULL);
}
/**
  * @brief  从串口接收指令
  */
void Task_Cmd(void* pvParameters)
{
    U_Printf("创建Task_Cmd，开始接收cmd. \r\n");
    while(1)
    {
        vTaskDelay(pdMS_TO_TICKS(100));
        //判断是否接收到一帧数据
        if(rx1_isbuff==0)
        {
            continue;
        }
        //对指令进行处理
        if(COMMAND("TEST"))
        {
            U_Printf("测试TEST \r\n");
        }
        else if(COMMAND("COMMAND") || COMMAND("HELP"))
        {
            U_Printf("指令COMMAND： \r\n");
            U_Printf("RESET : 软件复位单片机 \r\n");
            U_Printf("TASK_TEST : 开关串口输出测试 \r\n");
            U_Printf("CYLxx_ON/OFF: 传送带气缸开/关 \r\n");
            U_Printf("MOTORx_ON/OFF: 传送带开/关 \r\n");
            U_Printf("ALMR_ON/OFF(ALMG/Y/B): 指示灯红(绿/黄/警报器)开/关 \r\n");
            U_Printf("JXS_ON/OFF: JXS(未知)开/关");
        }
        //单片机复位
        else if(COMMAND("RESET"))
        {
            U_Printf("stm32将于1s后重启 \r\n");
            vTaskDelay(pdMS_TO_TICKS(1000));
            HAL_NVIC_SystemReset();
        }
        //开关串口输出测试
        else if(COMMAND("TASK_TEST"))
        {
            if(signtask_test==1)
            {
                signtask_test = 0;
                U_Printf("已关闭串口输出信号量(不包含串口日志) \r\n");
            }
            else
            {
                signtask_test = 1;
                U_Printf("已启用串口输出信号量 \r\n");
            }
        }
        //重置运行状态
        else if(COMMAND("RUN"))
        {
            U_Printf("解除错误，继续运行 \r\n");
            vTaskDelay(pdMS_TO_TICKS(1000));
            sign_run = 1;
        }
        else if(COMMAND("LOAD"))
        {
            U_Printf("装载sign_load，表示装料结束，传送带继续运行 \r\n（将盒子退出工作区）\r\n");
            vTaskDelay(pdMS_TO_TICKS(1000));
            sign_load = 1;
        }
        //传送带气缸
        else if(COMMAND("CYL11_ON")){U_Printf("CYL11_ON \r\n");UD_B1_SetCYL1(UD_CYL_ON);}
        else if(COMMAND("CYL12_ON")){U_Printf("CYL12_ON \r\n");UD_B1_SetCYL2(UD_CYL_ON);}
        else if(COMMAND("CYL13_ON")){U_Printf("CYL13_ON \r\n");UD_B1_SetCYL3(UD_CYL_ON);}
        else if(COMMAND("CYL14_ON")){U_Printf("CYL14_ON \r\n");UD_B1_SetCYL4(UD_CYL_ON);}
        else if(COMMAND("CYL11_OFF")){U_Printf("CYL11_OFF \r\n");UD_B1_SetCYL1(UD_CYL_OFF);}
        else if(COMMAND("CYL12_OFF")){U_Printf("CYL12_OFF \r\n");UD_B1_SetCYL2(UD_CYL_OFF);}
        else if(COMMAND("CYL13_OFF")){U_Printf("CYL13_OFF \r\n");UD_B1_SetCYL3(UD_CYL_OFF);}
        else if(COMMAND("CYL14_OFF")){U_Printf("CYL14_OFF \r\n");UD_B1_SetCYL4(UD_CYL_OFF);}
        else if(COMMAND("CYL21_ON")){U_Printf("CYL21_ON \r\n");UD_B2_SetCYL1(UD_CYL_ON);}
        else if(COMMAND("CYL22_ON")){U_Printf("CYL22_ON \r\n");UD_B2_SetCYL2(UD_CYL_ON);}
        else if(COMMAND("CYL23_ON")){U_Printf("CYL23_ON \r\n");UD_B2_SetCYL3(UD_CYL_ON);}
        else if(COMMAND("CYL24_ON")){U_Printf("CYL24_ON \r\n");UD_B2_SetCYL4(UD_CYL_ON);}
        else if(COMMAND("CYL21_OFF")){U_Printf("CYL21_OFF \r\n");UD_B2_SetCYL1(UD_CYL_OFF);}
        else if(COMMAND("CYL22_OFF")){U_Printf("CYL22_OFF \r\n");UD_B2_SetCYL2(UD_CYL_OFF);}
        else if(COMMAND("CYL23_OFF")){U_Printf("CYL23_OFF \r\n");UD_B2_SetCYL3(UD_CYL_OFF);}
        else if(COMMAND("CYL24_OFF")){U_Printf("CYL24_OFF \r\n");UD_B2_SetCYL4(UD_CYL_OFF);}
        //传送带
        else if(COMMAND("MOTOR1_ON")){U_Printf("MOTOR1_ON \r\n");UD_BELT1_SET(UD_ON);}
        else if(COMMAND("MOTOR1_OFF")){U_Printf("MOTOR1_OFF \r\n");UD_BELT1_SET(UD_OFF);}
        else if(COMMAND("MOTOR2_ON")){U_Printf("MOTOR2_ON \r\n");UD_BELT2_SET(UD_ON);}
        else if(COMMAND("MOTOR2_OFF")){U_Printf("MOTOR2_OFF \r\n");UD_BELT2_SET(UD_OFF);}
        //指示灯
        else if(COMMAND("ALMR_ON")){U_Printf("ALMR_ON \r\n");UD_ALM_RED(UD_ON);}
        else if(COMMAND("ALMY_ON")){U_Printf("ALMY_ON \r\n");UD_ALM_YELLOW(UD_ON);}
        else if(COMMAND("ALMG_ON")){U_Printf("ALMG_ON \r\n");UD_ALM_GREEN(UD_ON);}
        else if(COMMAND("ALMB_ON")){U_Printf("ALMB_ON \r\n");UD_ALM_BEE(UD_ON);}
        else if(COMMAND("ALMR_OFF")){U_Printf("ALMR_OFF \r\n");UD_ALM_RED(UD_OFF);}
        else if(COMMAND("ALMY_OFF")){U_Printf("ALMY_OFF \r\n");UD_ALM_YELLOW(UD_OFF);}
        else if(COMMAND("ALMG_OFF")){U_Printf("ALMG_OFF \r\n");UD_ALM_GREEN(UD_OFF);}
        else if(COMMAND("ALMB_OFF")){U_Printf("ALMB_OFF \r\n");UD_ALM_BEE(UD_OFF);}
        //jxs
        else if(COMMAND("JXS_ON")){U_Printf("JXS_ON \r\n");UD_JXS_SETOpen();}
        else if(COMMAND("JXS_OFF")){U_Printf("JXS_OFF \r\n");UD_JXS_SETLow();}
        else
        {
            U_Printf("No command found \r\n");
        }
        //处理完清标志
        rx1_isbuff=0;
    }
}