#ifndef __UINPUT_H__
#define __UINPUT_H__
#include "Ufunc.h"
#include "stdint.h"

//总控 -> 一键开机/关机
extern int8_t sign_start;
extern int8_t sign_stop;
//传送带1
extern int8_t sign_b1_sen1;
extern int8_t sign_b1_sen2;
extern int8_t sign_b1_sen3;
extern int8_t sign_b1_sen4;
//传送带2
extern int8_t sign_b2_sen1;
extern int8_t sign_b2_sen2;
extern int8_t sign_b2_sen3;
extern int8_t sign_b2_sen4;
//JXS
extern int8_t sign_fault;

//处理电路板的输入电平数据
void Task_Input(void* pvParameters);
//输出电平初始化
void Init_Output(void);
//通过串口输出电平数据
void Task_Input_SerialLog(void* pvParameters);

#endif
