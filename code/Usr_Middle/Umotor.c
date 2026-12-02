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
#define UMI1_ROLLLENGTH		0x09	//电机圈距
//#define UMI_GROUPADDR		--		//组地址
#define UMI1_SOFT_EN		0x0d	//软件使能位	0-不使能，1-使能
#define UMI1_STOPMODE		0x0d	//减速模式		0-急停，1-减速停止（根据运行模式）
//#define ------					//功能位/高低电平
#define UMI1_RESET_MAXSPEED	0x0F	//电机快速复位最大速度
//#define ------					//电机组中编号
/*  运行指令的步数是mcu_data[2]~[5]四个字节，其中[2]最终被方向覆盖，
    所以真正能表示的步数只有24位，超过这个值要钳位  */
#define UMI_PULSE_MAX		0xFFFFFFUL


/**
  * @brief  将num填入motor_data的2、3、4、5位
  * @add    在初始化阶段，要用到2~5位，
  * @add    在SendCmd阶段，用到3~5位，[2]是方向，发送缓冲区mcu_data[2](定义方向)，应该在这个函数之后
  */
static void Motor_NUM(uint32_t num,uint8_t* mcu_data)
{
	for(int i=5;i>=2;i--)
	{
		mcu_data[i]=(num&0xFF);
		num = num>>8;
	}
}
/**
  *	@brief  通过使用细分和步长，将mm转为脉冲量
  */
static uint32_t MMtoPULSE(uint16_t length_mm)
{
	//1个整步 = UMI_STEPLENGTH(um)，1个脉冲 = UMI_STEPLENGTH/UMI_PRESCALER(um)
	//所以 脉冲数 = length_mm * 1000 * UMI_PRESCALER / UMI_STEPLENGTH
	//例：UMI_STEPLENGTH=48、UMI_PRESCALER=2 -> 每脉冲24um -> 41.67脉冲/mm
	uint64_t um    = (uint64_t)length_mm * 1000U;
	uint64_t pulse = (um * UMI_PRESCALER + (UMI_STEPLENGTH/2)) / UMI_STEPLENGTH;//+半步长做四舍五入
	//步数字段最多4字节，且Motor_NUM的高字节会被方向覆盖，超出0xFFFFFF直接钳位
	if(pulse > UMI_PULSE_MAX)
	{
		pulse = UMI_PULSE_MAX;
	}
	return (uint32_t)pulse;
}
/**
  * @brief  对电机发送运行指令
  * @param  addr 		电机地址
  * @param  motor_mode	电机模式，MOTOR_MODE_XXX
  * @param  length_mm	移动长度，mm，正反作为方向
  * @retval 0正常 1失联 2报错
  */
int8_t Motor_SendCmd(uint8_t addr,int8_t motor_mode_xx,int16_t length_mm)
{
	uint8_t mcu_data[8] = {0x80,0,0,0,0,0,0,0};
	uint8_t motor_data[8];
	//先按步长和细分把mm换算成脉冲数（MMtoPULSE只处理正数，方向单独下发）
	uint32_t pulse = 0;
	if(length_mm<0)
	{
		pulse = MMtoPULSE((uint16_t)(-(int32_t)length_mm));
	}
	else
	{
		pulse = MMtoPULSE((uint16_t)length_mm);
	}
	//步数为0表示这一轴本段不需要动，直接返回，不要下发指令：
	//部分驱动器对"0步"的指令不应答，会白白等20s后误判成电机失联
	if(pulse==0)
	{
		return 0;
	}
	mcu_data[6] = addr;
	//设置参数
	mcu_data[1] = motor_mode_xx;
	Motor_NUM(pulse,mcu_data);
	//方向要在Motor_NUM之后写：否则会被步数的高字节覆盖（0反向，1正向）
	mcu_data[2] = (length_mm<0)?0:1;
	//发送指令
	CAN_Send8byte(addr, 8, mcu_data);
	uint16_t err_cnt = 0;
	//等待返回
	while(CAN_ListenID(addr, motor_data)==0)
	{
		//失联判断
		vTaskDelay(pdMS_TO_TICKS(10));
		err_cnt++;
		if(err_cnt>UM_TIMEOUT*100)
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
		vTaskDelay(pdMS_TO_TICKS(10));
		err_cnt++;
		if(err_cnt>UM_TIMEOUT*100)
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
	CAN_Send8byte(mcu_data[6], 8, mcu_data);//对方不会回复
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
		vTaskDelay(pdMS_TO_TICKS(50));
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
	//TX_BUFF清零
	for(int i=1;i<8;i++)
	{
		mcu_data[i] = 0;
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
	uint32_t param = 0;
	//发送空位
	mcu_data[1] = 0xFF;
	CAN_Send8byte(addr, 8, mcu_data);
	vTaskDelay(pdMS_TO_TICKS(100));
	CAN_Send8byte(addr, 8, mcu_data);
	vTaskDelay(pdMS_TO_TICKS(100));
	//初速度
	param = MMtoPULSE(UMI_SPEED_INITIAL);
	Motor_NUM(param,mcu_data);
	mcu_data[1] = UMI1_SPEED_INITIAL;
	if(Motor_SetParam(addr,mcu_data)!=0){return 1;}
	//最大速度
	param = MMtoPULSE(UMI_SPEED_MAX);
	Motor_NUM(param,mcu_data);
	mcu_data[1] = UMI1_SPEED_MAX;
	if(Motor_SetParam(addr,mcu_data)!=0){return 1;}
	//匀速速度
	param = MMtoPULSE(UMI_SPEED_CONSTANT);
	Motor_NUM(param,mcu_data);
	mcu_data[1] = UMI1_SPEED_CONSTANT;
	if(Motor_SetParam(addr,mcu_data)!=0){return 1;}
	//复位速度
	param = MMtoPULSE(UMI_SPEED_RESET);
	Motor_NUM(param,mcu_data);
	mcu_data[1] = UMI1_SPEED_RESET;
	if(Motor_SetParam(addr,mcu_data)!=0){return 1;}
	//加速度
	param = MMtoPULSE(UMI_SPEED_ACC);
	Motor_NUM(param,mcu_data);
	mcu_data[1] = UMI1_SPEED_ACC;
	if(Motor_SetParam(addr,mcu_data)!=0){return 1;}
	//复位限制步数
	Motor_NUM(UMI_RESET_STEP,mcu_data);
	mcu_data[1] = UMI1_RESET_STEP;
	if(Motor_SetParam(addr,mcu_data)!=0){return 1;}
	//是否超过光开关
	mcu_data[1] = UMI1_OVERLIGHT;
	mcu_data[2] = UMI_OVERLIGHT;
	if(Motor_SetParam(addr,mcu_data)!=0){return 1;}
	//电机细分
	mcu_data[1] = UMI1_PRESCALER;
	mcu_data[2] = UMI_PRESCALER;
	if(Motor_SetParam(addr,mcu_data)!=0){return 1;}
	//电机圈数
	mcu_data[1] = UMI1_ROLLLENGTH;
	Motor_NUM(UMI_ROLLLENGTH,mcu_data);
	if(Motor_SetParam(addr, mcu_data)!=0){return 1;}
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
  * @param  dir 方向修正参数 
  * @param  use_XY 是否使用UM_X[]和UM_Y[]作为复位参考，0->否 1->是
  * @retval 0->正常运行 其他->来自Motor_SendCmd的通信异常
  */
int8_t Motor_Reset(uint8_t addr,int8_t dir,uint8_t first_time)
{
	//已到达位置
	if(Motor_CheckLight(addr)==UM_LIGHT_COVERED)
	{
		return 0;
	}
	uint16_t step = (addr==UM_ADDRX)?UM_X[5]:UM_Y[5];
	//这里有光电管限位，只要尽量大就可以
	//光电管限制不了
	int8_t retval = 0;
	if(first_time==1)
	{
		retval = Motor_SendCmd(addr, MOTOR_MODE_CONSTANT,-step*dir);
		if(retval!=0)
		{//异常
			return retval;
		}
	}
	uint8_t err_cnt = 0;
	while(Motor_CheckLight(addr)!=UM_LIGHT_COVERED)
	{
		retval = Motor_SendCmd(addr, MOTOR_MODE_CONSTANT,-UM_RESET_DLENGTH*dir);
		if(retval!=0)
		{//异常
			return retval;
		}	
		if(err_cnt++>=100)
		{
			sign_motor_state = 3;
			err_motor_addr = addr;
			return 3;
		}
		while(sign_run!=1)
		{
			vTaskDelay(pdMS_TO_TICKS(50));
		}
	}
	return retval;
}
