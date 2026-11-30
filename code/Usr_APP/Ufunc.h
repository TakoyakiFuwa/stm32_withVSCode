#ifndef __UFUNC_H__
#define __UFUNC_H__
#include "stm32f1xx_hal.h"

void Task_Run(void* pvParameters);
void Task_Belt1(void* pvParameters);
void Task_Belt2(void* pvParameters);
void Task_MotorXY(void* pvParameters);
void Task_Error(void* pvParameters);
void Task_Test(void *pvParameters);

#endif
