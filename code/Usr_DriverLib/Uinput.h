#ifndef __UINPUT_H__
#define __UINPUT_H__
#include "stdint.h"

//总控 -> 一键开机/关机
extern int8_t sign_start;
extern int8_t sign_stop;
//传送带1
extern int8_t sign_sen1_b1;
extern int8_t sign_sen2_b1;
extern int8_t sign_sen3_b1;
extern int8_t sign_sen4_b1;
//传送带2
extern int8_t sign_sen1_b2;
extern int8_t sign_sen2_b2;
extern int8_t sign_sen3_b2;
extern int8_t sign_sen4_b2;
//JXS
extern int8_t sign_fault;

//处理电路板的输入电平数据
void Task_Input(void* pvParameters);

#endif
