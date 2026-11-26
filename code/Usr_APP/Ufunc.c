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
#include "Uprintf.h"
#include "Ucan.h"
#include "Uinput.h"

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
