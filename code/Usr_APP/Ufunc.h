#ifndef __UFUNC_H__
#define __UFUNC_H__
#include "stm32f1xx_hal.h"

//指示灯
void Task_Run(void* pvParameters);
//传送带
void Task_Belt1(void* pvParameters);
void Task_Belt2(void* pvParameters);
//限位电机XY
void Task_MotorX(void* pvParameters);
void Task_MotorY(void* pvParameters);
//机械手
void Task_JXS(void* pvParameters);
//一键开关 Start&STOP
void Task_Switch(void* pvParameters);
//错误处理
void Task_Error(void* pvParameters);
//测试线程
void Task_Test(void *pvParameters);

//调试用
extern int8_t sign_load_motorXY;

#endif
