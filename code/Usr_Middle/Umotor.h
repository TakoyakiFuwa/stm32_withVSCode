#ifndef __UMOTOR_H__
#define __UMOTOR_H__
#include "stdint.h"

#define MOTOR_MODE_ACC		0x20	//加减速模式
#define MOTOR_MODE_CONSTANT	0x21 	//匀速模式

//以下内容均需要CAN通信参与，需要在Task_Cmd_CAN之后工作

//电机参数初始化
int8_t Init_Motor(uint8_t motor_index);
//向电机发送指令（加减速运行）
int8_t Motor_SendCmd(uint8_t addr,int8_t motor_mode_xx,int16_t length_mm);
//检查光电管状态
int8_t Motor_CheckLight(uint8_t addr);
//电机复位
int8_t Motor_Reset(uint8_t addr,int8_t dir,uint8_t first_time);

#endif
