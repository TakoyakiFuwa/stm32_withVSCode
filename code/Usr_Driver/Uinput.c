#include "Uinput.h"
/*  STM32库  */
#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_cortex.h"
#include "stm32f1xx_hal_gpio.h"
/*  OS库  */
#include "FreeRTOS.h"
#include "task.h"
/*  宏定义  */
#include "Udef.h"
/*  底层驱动  */
#include "Uprintf.h"

//总控 -> 一键开机/关机
int8_t sign_start = 0;
int8_t sign_stop = 0;
//传送带1 -> 传感器信号、不包含气缸控制
int8_t sign_b1_sen1 = 0;
int8_t sign_b1_sen2 = 0;
int8_t sign_b1_sen3 = 0;
int8_t sign_b1_sen4 = 0; 
//传送带2 -> 传感器信号、不包含气缸控制
int8_t sign_b2_sen1 = 0;
int8_t sign_b2_sen2 = 0;
int8_t sign_b2_sen3 = 0;
int8_t sign_b2_sen4 = 0; 
//jxs
int8_t sign_fault = 0;

/**
  * @brief  监听信号输入，低电平置1
  */
static int8_t ListenInput_L(GPIO_TypeDef* GPIOX,uint16_t GPIO_PIN_X,int8_t* sign)
{
    if(HAL_GPIO_ReadPin(GPIOX,GPIO_PIN_X)==GPIO_PIN_RESET)
    {
        *sign = 1;
        return 1;
    }
    else 
    {
        *sign = 0;
        return 0;
    }
    return 0;
}
/**
  * @brief  监听信号输入，高电平置1
  */
/*
static int8_t ListenInput_H(GPIO_TypeDef* GPIOX,uint16_t GPIO_PIN_X,int8_t* sign)
{
    if(HAL_GPIO_ReadPin(GPIOX,GPIO_PIN_X)==GPIO_PIN_SET)
    {
        *sign = 1;
        return 1;
    }
    else 
    {
        *sign = 0;
        return 0;
    }
    return 0;
}
*/

/**
  * @brief  更改信号量
  */
void Task_Input(void* pvParameters)
{
    while(1)
    {
        vTaskDelay(pdMS_TO_TICKS(20));
        ListenInput_L(UD_GPIO_START,UD_PIN_START,&sign_start);
        ListenInput_L(UD_GPIO_STOP,UD_PIN_STOP,&sign_stop);
        ListenInput_L(UD_GPIO_BELT1,UD_PIN_B1_SENSOR1,&sign_b1_sen1);
        ListenInput_L(UD_GPIO_BELT1,UD_PIN_B1_SENSOR2,&sign_b1_sen2);
        ListenInput_L(UD_GPIO_BELT1,UD_PIN_B1_SENSOR3,&sign_b1_sen3);
        ListenInput_L(UD_GPIO_BELT1,UD_PIN_B1_SENSOR4,&sign_b1_sen4);
        ListenInput_L(UD_GPIO_BELT2,UD_PIN_B2_SENSOR1,&sign_b2_sen1);
        ListenInput_L(UD_GPIO_BELT2,UD_PIN_B2_SENSOR2,&sign_b2_sen2);
        ListenInput_L(UD_GPIO_BELT2,UD_PIN_B2_SENSOR3,&sign_b2_sen3);
        ListenInput_L(UD_GPIO_BELT2,UD_PIN_B2_SENSOR4,&sign_b2_sen4);
        ListenInput_L(UD_GPIO_FAULT,UD_PIN_FAULT,&sign_fault);
    }
}
/**
  * @brief  测试线程
  */
void Task_Input_SerialLog(void* pvParameters)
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
