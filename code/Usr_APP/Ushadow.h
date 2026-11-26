#ifndef __USHADOW_H__
#define __USHADOW_H__
#include "stm32f1xx_hal.h"

void USR_Init(void);
void Start_Task(void* pvParameters);
void Task_Cmd(void* pvParameters);

#endif
