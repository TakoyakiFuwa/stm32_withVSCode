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
#include "Ucan.h"
#include "Uinput.h"
#include "Uflash.h"
/*  中间层  */
#include "Uprintf.h"
#include "Umotor.h"
#include "Ujxs.h"
/*  具体操作函数  */
#include "Ufunc.h"

/**
  * @brief  初始化
  */
void USR_Init(void)
{
    //串口 RX
    U_RxStart();
    //掉电参数区Flash初始化（把参数页读入RAM缓存）
    Init_UFlash();
    //输出用的电平初始化
    Init_Output();
    //电机(CAN)发送初始化参数
    //这个函数用到了vTaskDelay，所以放到线程里
//    Init_Motor(UM_ADDRX);
}
/**
  * @brief  创建其他线程的线程 
  */
extern int8_t sign_load;
void Start_Task(void* pvParameters)
{
    //指示灯，用于闪烁
    xTaskCreate(Task_Run,"Task_RUN",32,NULL,tskIDLE_PRIORITY+2,NULL);
    //监听串口收到的指令
    xTaskCreate(Task_Cmd,"Cmd",128,NULL,tskIDLE_PRIORITY+2,NULL);
    //监听CAN收到的内容
    xTaskCreate(Task_Cmd_CAN,"CAN",128,NULL,tskIDLE_PRIORITY+3,NULL);
    //错误处理
    xTaskCreate(Task_Error,"Error",128,NULL,tskIDLE_PRIORITY+2,NULL);
    //一键开关
    xTaskCreate(Task_Switch,"Switch",64,NULL,tskIDLE_PRIORITY+3,NULL);
    //用于测试的线程
//    xTaskCreate(Task_Test,"Test",128,NULL,tskIDLE_PRIORITY+2,NULL);
    //通过串口输出读取到的信号信息
#ifdef UD_Serial_LOG
    xTaskCreate(Task_Input_SerialLog,"Input_SerialLog",64,NULL,tskIDLE_PRIORITY+2,NULL);
#endif
    //信号输入
    xTaskCreate(Task_Input,"Input",32,NULL,tskIDLE_PRIORITY+4,NULL);
    //传送带1/2流程
//    xTaskCreate(Task_Belt1,"Belt1",128,NULL,tskIDLE_PRIORITY+3,NULL);
//    xTaskCreate(Task_Belt2,"Belt2",128,NULL,tskIDLE_PRIORITY+3,NULL);
    //电机X/Y流程
    if(Init_Motor(UM_ADDRX)!=0){sign_run=4;}
    vTaskDelay(pdMS_TO_TICKS(100));
    if(Init_Motor(UM_ADDRY)!=0){sign_run=4;}
    vTaskDelay(pdMS_TO_TICKS(100));
    xTaskCreate(Task_MotorX,"MotorX",128,NULL,tskIDLE_PRIORITY+3,NULL);
    xTaskCreate(Task_MotorY,"MotorY",128,NULL,tskIDLE_PRIORITY+3,NULL);
//    xTaskCreate(Task_JXS,"JXS",64,NULL,tskIDLE_PRIORITY+1,NULL);
    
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
            U_Printf("JXS_ON/OFF: JXS(未知)开/关 \r\n");
            U_Printf("NEXT : 调试用，手动推进sign_load(模拟装料完成) \r\n");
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
            if(sign_run!=1)
            {
                U_Printf("解除错误，继续运行 \r\n");
                vTaskDelay(pdMS_TO_TICKS(1000));
                sign_run = 1;
            }
            else
            {
                U_Printf("暂停运行，暂停代码为急停按键触发 \r\n");
                sign_run = 2;
            }
        }
        else if(COMMAND("FX"))
        {
            U_Printf("X电机前进20mm \r\n");
            Motor_SendCmd(UM_ADDRX, MOTOR_MODE_CONSTANT, 20*UM_DIRX);
        }
        else if(COMMAND("BX"))
        {
            U_Printf("X电机后退20mm \r\n");
            Motor_SendCmd(UM_ADDRX, MOTOR_MODE_CONSTANT, -20*UM_DIRX);
        }
        else if(COMMAND("FY"))
        {
            U_Printf("Y电机前进20mm \r\n");
            Motor_SendCmd(UM_ADDRY, MOTOR_MODE_CONSTANT, 20*UM_DIRY);
        }
        else if(COMMAND("BY"))
        {
            U_Printf("Y电机后退20mm \r\n");
            Motor_SendCmd(UM_ADDRY, MOTOR_MODE_CONSTANT, -20*UM_DIRY);
        }
        //传送带1（必须放在"电机调试MOTOR1"之前：COMMAND()是前缀匹配，
        //否则输入MOTOR1_ON会被COMMAND("MOTOR1")先吃掉，变成让X轴走2000步）
        else if(COMMAND("MOTOR1_ON")){U_Printf("MOTOR1_ON \r\n");UD_BELT1_SET(UD_ON);}
        else if(COMMAND("MOTOR1_OFF")){U_Printf("MOTOR1_OFF \r\n");UD_BELT1_SET(UD_OFF);}
        else if(COMMAND("CHECK_LIGHTX"))
        {
            U_Printf("检查X电机光电管状态为：[%d] \r\n",Motor_CheckLight(UM_ADDRX));
        }
        else if(COMMAND("CHECK_LIGHTY"))
        {
            U_Printf("检查Y电机光电管状态为：[%d] \r\n",Motor_CheckLight(UM_ADDRY));
        }
        else if(COMMAND("LOAD"))
        {
            U_Printf("装载sign_load，表示传送带到达位置，等待装料\r\n");
            vTaskDelay(pdMS_TO_TICKS(1000));
            sign_load = 1;
        }
        else if(COMMAND("NEXT"))
        {
            //纯调试用：代替还没写的机械手线程，手动推进 sign_load
            //  2~6 -> 第1~5个位置装料完成   7 -> 六个位置全部装完
            //  传送带线程被注释掉时，靠这条指令才能让XY走完一轮，正式联调时删掉
            //  0/1 -> 2 开始新一轮；2~6 逐级推进；7 按一次回到 2 重新跑一轮
            if(sign_load>=7||sign_load<1){sign_load = 1;}
            else{sign_load++;}
            U_Printf("当前sign_load=[%d] \r\n",sign_load);
        }
        else if(COMMAND("AUTO"))
        {
            U_Printf("限位电机自动运行 \r\n");
            sign_run = 1;   //按下开始按钮
            sign_load = 1;  //传送带就位
            while(sign_run==1)
            {
                //关于sign_load与sign_load_motorXY是模拟机械手线程的交互
                while(sign_load_motorXY!=1)
                {
                    vTaskDelay(pdMS_TO_TICKS(50));
                }
                sign_load_motorXY = 0;
                vTaskDelay(pdMS_TO_TICKS(800));//这个延时模拟机械手扔下吸管的停顿时间
                sign_load++;
                if(sign_load>=7||sign_load==1)
                {
                    //当sign_load==7时，传送带运动，结束时会将sign_load=1
                    vTaskDelay(pdMS_TO_TICKS(500));//模拟传送带运动时间
                    sign_load = 1;
                    //此时机械手会对限位电机进行判断等待
                    while(sign_load_motorXY!=1){vTaskDelay(pdMS_TO_TICKS(50));}
                    //限位电机到位后 sign_load_motorXY==1 ,机械手扔下吸管，并增加sign_load到"2"，指示限位电机到2号位置
                    vTaskDelay(pdMS_TO_TICKS(800));//这里仿真机械手扔下吸管的停顿时间
                }
                //串口提示
                U_Printf("当前sign_load=[%d] \r\n",sign_load);
            }
        }
        else if(COMMAND("FLASH_IN"))
        {
            UFlash_Write(0, 0x1234);
            UFlash_Write(1, 0xABCD);
            UFlash_Write(20, 0x8899);
            U_Printf("FLASH写入完成 \r\n");
        }
        else if(COMMAND("FLASH_OUT"))
        {
            U_Printf("FLASH读出:[%h]、[%h]、[%h]",UFlash_Read(0),UFlash_Read(1),UFlash_Read(20));
        }
        //传送带气缸
        else if(COMMAND("CYL11_ON")){U_Printf("CYL11_ON \r\n");UD_B1_SetCYL1(UD_ON);}
        else if(COMMAND("CYL12_ON")){U_Printf("CYL12_ON \r\n");UD_B1_SetCYL2(UD_ON);}
        else if(COMMAND("CYL13_ON")){U_Printf("CYL13_ON \r\n");UD_B1_SetCYL3(UD_ON);}
        else if(COMMAND("CYL14_ON")){U_Printf("CYL14_ON \r\n");UD_B1_SetCYL4(UD_ON);}
        else if(COMMAND("CYL11_OFF")){U_Printf("CYL11_OFF \r\n");UD_B1_SetCYL1(UD_OFF);}
        else if(COMMAND("CYL12_OFF")){U_Printf("CYL12_OFF \r\n");UD_B1_SetCYL2(UD_OFF);}
        else if(COMMAND("CYL13_OFF")){U_Printf("CYL13_OFF \r\n");UD_B1_SetCYL3(UD_OFF);}
        else if(COMMAND("CYL14_OFF")){U_Printf("CYL14_OFF \r\n");UD_B1_SetCYL4(UD_OFF);}
        else if(COMMAND("CYL21_ON")){U_Printf("CYL21_ON \r\n");UD_B2_SetCYL1(UD_ON);}
        else if(COMMAND("CYL22_ON")){U_Printf("CYL22_ON \r\n");UD_B2_SetCYL2(UD_ON);}
        else if(COMMAND("CYL23_ON")){U_Printf("CYL23_ON \r\n");UD_B2_SetCYL3(UD_ON);}
        else if(COMMAND("CYL24_ON")){U_Printf("CYL24_ON \r\n");UD_B2_SetCYL4(UD_ON);}
        else if(COMMAND("CYL21_OFF")){U_Printf("CYL21_OFF \r\n");UD_B2_SetCYL1(UD_OFF);}
        else if(COMMAND("CYL22_OFF")){U_Printf("CYL22_OFF \r\n");UD_B2_SetCYL2(UD_OFF);}
        else if(COMMAND("CYL23_OFF")){U_Printf("CYL23_OFF \r\n");UD_B2_SetCYL3(UD_OFF);}
        else if(COMMAND("CYL24_OFF")){U_Printf("CYL24_OFF \r\n");UD_B2_SetCYL4(UD_OFF);}
        //传送带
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
//        else if(COMMAND("JXS_ON")){U_Printf("JXS_ON \r\n");UD_JXS_SETOpen();}
//        else if(COMMAND("JXS_OFF")){U_Printf("JXS_OFF \r\n");UD_JXS_SETLow();}
        else
        {
            U_Printf("No command found \r\n");
        }
        //处理完清标志
        rx1_isbuff=0;
    }
}