#include "Umotor.h"
/*  OS库  */
#include "FreeRTOS.h"
#include "projdefs.h"
#include "task.h"
/*  底层驱动库  */
#include "Ucan.h"
#include "Udef.h"
/*  中间层  */
#include "Uprintf.h"
#include <stdint.h>

#define UMI1_SPEED_INITIAL  0x01	//初速度 
#define UMI1_SPEED_MAX      0x02	//最大速度	
#define UMI1_SPEED_CONSTANT 0x03	//匀速
#define UMI1_SPEED_RESET	0x04	//复位速度
#define UMI1_SPEED_ACC		0x05	//加速度
#define UMI1_RESET_STEP		0x06	//复位限制步数
#define UMI1_OVERLIGHT		0x07	//限制是否超过光开关 0/1:复位限制  2运行超过光开关
#define UMI1_PRESCALER		0x08	//电机细分
//#define UMI_GROUPADDR		--		//组地址
#define UMI1_SOFT_EN		0x0d	//软件使能位	0-不使能，1-使能
#define UMI1_STOPMODE		0x0d	//减速模式		0-急停，1-减速停止（根据运行模式）
//#define ------					//功能位/高低电平
#define UMI1_RESET_MAXSPEED	0x0F	//电机快速复位最大速度
//#define ------					//电机组中编号

/**
  * @brief  将num填入motor_data的3、4、5位
  * @add    num 需要乘UMI_PRESCALER（电机细分） 
  */
static void Motor_NUM(uint32_t num,uint8_t* mcu_data)
{
	for(int i=5;i>=3;i--)
	{
		mcu_data[i]=(num&0xFF);
		num = num>>8;
	}
}
/**
  * @brief  对电机发送运行指令
  * @param  addr 		电机地址
  * @param  motor_mode	电机模式，MOTOR_MODE_XXX
  * @param  step		脉冲数(已乘细分数量)
  * @retval 0正常 1失联 2报错
  */
int8_t Motor_SendCmd(uint8_t addr,int8_t motor_mode_xx,int16_t step)
{
	uint8_t mcu_data[8] = {0x80,0,0,0,0,0,0,0};
	uint8_t motor_data[8];
	//步数为0表示这一轴本段不需要动，直接返回，不要下发指令：
	//部分驱动器对"0步"的指令不应答，会白白等20s后误判成电机失联
	if(step==0)
	{
		return 0;
	}
	mcu_data[6] = addr;
	//设置参数
	mcu_data[1] = motor_mode_xx;
	if(step<0)
	{
		mcu_data[2] = 0;
		step = -step;
	}
	else
	{
		mcu_data[2] = 1;
	}
	Motor_NUM(step*UMI_PRESCALER,mcu_data);
	//发送指令
	CAN_Send8byte(addr, 8, mcu_data);
	uint16_t err_cnt = 0;
	//等待返回
	while(CAN_ListenID(addr, motor_data)==0)
	{
		//失联判断
		vTaskDelay(pdMS_TO_TICKS(20));
		err_cnt++;
		if(err_cnt>UM_TIMEOUT*50)
		{
			U_Printf("Motor_SendCmd:电机失联 \r\n");
			sign_motor_state = 1;
			err_motor_addr = addr;
			return 1;//电机失联
		}
	}
	//核对返回值
	if(motor_data[1]!=0x03)
	{
		U_Printf("Motor_SendCmd:电机报错 \r\n");
		sign_motor_state = 2;
		err_motor_addr = addr;
		return 2;//电机报错	
	}
	//等待执行完成
	err_cnt = 0;
	while(CAN_ListenID(addr, motor_data)==0)
	{
		//失联判断
		vTaskDelay(pdMS_TO_TICKS(20));
		err_cnt++;
		if(err_cnt>UM_TIMEOUT*50)
		{
			U_Printf("Motor_SendCmd:电机失联 \r\n");
			sign_motor_state = 1;
			err_motor_addr = addr;
			return 1;//电机失联，重试
		}
	}
	mcu_data[6] = motor_data[6];
	//核对返回值
	if(motor_data[1]!=0x02)
	{
		U_Printf("Motor_SendCmd:电机报错 \r\n");
		sign_motor_state = 2;
		err_motor_addr = addr;
		return 2;//电机报错	
	}
	//应答
	mcu_data[1] = 0xFF;
	CAN_Send8byte(mcu_data[6], 8, mcu_data);
//	sign_motor_state = 0 ;
	return 0;//正常退出
}
/**
  *	@brief  发送参数后会返回81 03 参数类型 0 0 0 addr
  * @param  addr 电机地址
  * @retval 0->正常运行 1->电机失联 2->电机报错
  *	@add	需要提前配置好mcu_data 再调用这个函数发送
  *	@add	两台电机的初始化不能同时进行，即不能将初始化放在两个线程里
  */
static int8_t Motor_SetParam(uint8_t addr,uint8_t* mcu_data)
{
	uint8_t motor_data[8];
	mcu_data[6] = addr;
	//发送参数
	CAN_Send8byte(addr, 8, mcu_data);
	uint16_t err_cnt = 0;
	//等待返回
	while(CAN_ListenID(addr, motor_data)==0)
	{//做失联判断
		vTaskDelay(pdMS_TO_TICKS(20));
		err_cnt++;
		if(err_cnt>UM_TIMEOUT*5)
		{		
			U_Printf("Init_Motor:电机失联 \r\n");
			sign_motor_state = 1;
			err_motor_addr = addr;
			return 1;//电机失联
		}
	}
	//核对电机的返回值
	if(motor_data[1]!=0x03 || motor_data[2]!=mcu_data[1])
	{
		U_Printf("Init_Motor:电机报错 \r\n");
		sign_motor_state = 2;
		err_motor_addr = addr;
		return 2;//电机报错
	}
//	sign_motor_state = 0;
	return 0;//正常退出
}
/**
  * @brief  配置电机
  * @retval 0->正常运行 1->电机失联
  * @add	需要放置在Task_Cmd_CAN线程创建之后
  */
int8_t Init_Motor(uint8_t addr)
{
	uint8_t mcu_data[8] = {0x80,0,0,0,0,0,0,0};
    //设置电机号
	mcu_data[0] = 0x80;
    mcu_data[6] = addr;
	//发送空位
	mcu_data[1] = 0xFF;
	CAN_Send8byte(addr, 8, mcu_data);
	//初速度
	mcu_data[1] = UMI1_SPEED_INITIAL;
	mcu_data[2] = 0;
	Motor_NUM(UMI_SPEED_INITIAL*UMI_PRESCALER,mcu_data);
	if(Motor_SetParam(addr,mcu_data)!=0){return 1;}
	//最大速度
	mcu_data[1] = UMI1_SPEED_MAX;
	mcu_data[2] = 0;
	Motor_NUM(UMI_SPEED_MAX*UMI_PRESCALER,mcu_data);
	if(Motor_SetParam(addr,mcu_data)!=0){return 1;}
	//匀速速度
	mcu_data[1] = UMI1_SPEED_CONSTANT;
	mcu_data[2] = 0;
	Motor_NUM(UMI_SPEED_CONSTANT*UMI_PRESCALER,mcu_data);
	if(Motor_SetParam(addr,mcu_data)!=0){return 1;}
	//复位速度
	mcu_data[1] = UMI1_SPEED_RESET;
	mcu_data[2] = 0;
	Motor_NUM(UMI_SPEED_RESET*UMI_PRESCALER,mcu_data);
	if(Motor_SetParam(addr,mcu_data)!=0){return 1;}
	//加速度
	mcu_data[1] = UMI1_SPEED_ACC;
	mcu_data[2] = 0;
	Motor_NUM(UMI_SPEED_ACC*UMI_PRESCALER,mcu_data);
	if(Motor_SetParam(addr,mcu_data)!=0){return 1;}
	//复位限制步数
	mcu_data[1] = UMI1_RESET_STEP;
	mcu_data[2] = 0;
	Motor_NUM(UMI_RESET_STEP*UMI_PRESCALER,mcu_data);
	if(Motor_SetParam(addr,mcu_data)!=0){return 1;}
	//是否超过光开关
	mcu_data[1] = UMI1_OVERLIGHT;
	mcu_data[2] = UMI_OVERLIGHT;
	if(Motor_SetParam(addr,mcu_data)!=0){return 1;}
	//电机细分
	mcu_data[1] = UMI1_PRESCALER;
	mcu_data[2] = UMI_PRESCALER;
	if(Motor_SetParam(addr,mcu_data)!=0){return 1;}
	//软件使能
	mcu_data[1] = UMI1_SOFT_EN;
	mcu_data[2] = UMI_SOFT_EN;
	mcu_data[3] = UMI_STOPMODE;	//停止模式
	if(Motor_SetParam(addr,mcu_data)!=0){return 1;}
	//快速复位最大速度
	mcu_data[1] = UMI1_RESET_MAXSPEED;
	mcu_data[2] = (UMI_RESET_MAXSPEED>>8);
	mcu_data[3] = (UMI_RESET_MAXSPEED&0xFF);
	if(Motor_SetParam(addr,mcu_data)!=0){return 1;}
	U_Printf("Init_Motor: 电机初始化完成 \r\n");
	return 0;
}
/**
  * @brief  检查光电管状态
  * @retval 0/1->光电管状态 2->电机异常，异常原因查sign_motor_state
  */
int8_t Motor_CheckLight(uint8_t addr)
{
	uint8_t mcu_data[8] = {0x80,0,0,0,0,0,0,0};
	uint8_t motor_data[8];
	mcu_data[6] = addr;
	mcu_data[1] = 0x12;
	//发送参数
	CAN_Send8byte(addr, 8, mcu_data);
	uint16_t err_cnt = 0;
	//等待返回
	while(CAN_ListenID(addr, motor_data)==0)
	{//做失联判断
		vTaskDelay(pdMS_TO_TICKS(20));
		err_cnt++;
		if(err_cnt>UM_TIMEOUT*50)
		{		
			U_Printf("Motor_CheckLight:电机失联 \r\n");
			sign_motor_state = 1;
			err_motor_addr = addr;
			return 2;//电机失联，重试
		}
	}
	//核对电机的返回值
	if(motor_data[1]!=0x04)
	{
		U_Printf("Motor_CheckLight:电机报错 \r\n");
		sign_motor_state = 2;
		err_motor_addr = addr;
		return 2;
	}
	return motor_data[2];
}
/**
  * @brief  电机复位
  * @retval 0->正常运行 其他->来自Motor_SendCmd的通信异常
  */
int8_t Motor_Reset(uint8_t addr)
{
	//已到达位置
	if(Motor_CheckLight(addr)==UM_LIGHT_COVERED)
	{
		return 0;
	}
	uint16_t step = (addr==UM_ADDRX)?UM_X[5]:UM_Y[5];
	step+=200;
	//这里有光电管限位，只要尽量大就可以
	int8_t retval = Motor_SendCmd(addr, MOTOR_MODE_ACC,-step);
	if(retval!=0)
	{//异常
		return retval;
	}
	uint8_t err_cnt = 0;
	while(Motor_CheckLight(addr)!=UM_LIGHT_COVERED)
	{
		retval = Motor_SendCmd(addr, MOTOR_MODE_CONSTANT,-200);
		if(retval!=0)
		{//异常
			return retval;
		}	
		if(err_cnt++>=10)
		{
			sign_motor_state = 3;
			err_motor_addr = addr;
			return 3;
		}
	}
	return retval;
}
