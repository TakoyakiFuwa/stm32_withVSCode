#ifndef __UMOTOR_H__
#define __UMOTOR_H__
#include "stdint.h"

#define MOTOR_MODE_ACC		0x20	//加减速模式
#define MOTOR_MODE_CONSTANT	0x21 	//匀速模式

//电机参数初始化
void Init_Motor(uint8_t motor_index);
//电机发送指令（加减速运行）
int8_t Motor_SendCmd(uint8_t addr,int8_t dir,int8_t motor_mode,uint16_t step);
//检查光电管状态
int8_t Motor_CheckLight(uint8_t addr);

#endif
