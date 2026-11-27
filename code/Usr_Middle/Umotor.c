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


        
#define UMI_SPEED_INITIAL   10		//初速度 
#define UMI_SPEED_MAX       60		//最大速度	
#define UMI_SPEED_CONSTANT  30		//匀速
#define UMI_SPEED_RESET		30		//复位速度
#define UMI_SPEED_ACC		10		//加速度
#define UMI_RESET_STEP		60		//复位限制步数
#define UMI_OVERLIGHT		0		//限制是否超过光开关 0/1:复位限制  2运行超过光开关
#define UMI_PRESCALER		10		//电机细分
//#define UMI_GROUPADDR		--		//组地址
#define UMI_SOFT_EN			1		//软件使能位	0-不使能，1-使能
#define UMI_STOPMODE		1		//减速模式		0-急停，1-减速停止（根据运行模式）
//#define ------					//功能位/高低电平
#define UMI_RESET_MAXSPEED	60		//电机快速复位最大速度
//#define ------					//电机组中编号

uint8_t motor_data[8] = {0x81,0,0,0,0,0,0,0};
uint8_t mcu_data[8] = {0x80,0,0,0,0,0,0,0};


/**
  * @brief  将num填入motor_data的3、4、5位
  */
static void Motor_NUM(uint32_t num)
{
	U_Printf("%H->",num);
	for(int i=3;i<=5;i++)
	{
		motor_data[i]=(num&0xFF);
		num = num>>8;
	}
	U_Printf("%H-%H-%H \r\n",motor_data[3],motor_data[4],motor_data[5]);
}

static int8_t Motor_SendCmd(void)
{

}
/**
  *	@brief  发送参数后会返回81 03 参数类型 0 0 0 addr
  * @param  addr 电机地址
  * @retval 0->正常运行 1->电机失联 2->电机报错
  *	@add	需要提前配置好mcu_data 再调用这个函数发送
  */
static int8_t Inner_Motor_SetParam(uint32_t addr)
{
	mcu_data[6] = addr;
	//发送参数
	CAN_Send8byte(addr, 8, mcu_data);
	uint32_t addr_return = 0;
	uint16_t err_cnt = 0;
	//等待返回
	while(CAN_Receive8byte(&addr_return, motor_data)==0)
	{//做失联判断
		vTaskDelay(pdMS_TO_TICKS(100));
		err_cnt++;
		if(err_cnt>UM_TIMEOUT*10)
		{		
#ifdef UD_Serial_LOG
		U_Printf("Init_Motor:电机失联 \r\n");
#endif
			return 1;//电机失联，重试
		}
	}
	//核对电机的返回值
	if(motor_data[2]!=0x03 || motor_data[3]!=mcu_data[3])
	{
#ifdef UD_Serial_LOG
		U_Printf("Init_Motor:电机报错 \r\n");
#endif
		return 2;//电机报错，重试
	}
		//地址不一致，报警报
	if(motor_data[6]!=addr)
	{
#ifdef UD_Serial_LOG
		U_Printf("Init_Motor:地址异常 \r\n");
#endif
	}
	return 0;//正常退出
}
static int8_t Motor_SetParam(uint32_t addr)
{
	int8_t retval = 0;
	for(int i=0;i<UM_MAX_ERR;i++)
	{
		vTaskDelay(pdMS_TO_TICKS(3000));
		retval = Inner_Motor_SetParam(addr);
		if(retval==0)
		{//正常退出
			return 0;
		}
	}
	//超过最大次数，报错（失联/超过报错次数）
	sign_motor_state = retval;
	return retval;
}

/**
  * @brief  配置电机
  */
void Init_Motor(int8_t addr)
{
    //设置电机号
	mcu_data[0] = 0x80;
    mcu_data[6] = addr;
	vTaskDelay(2000);
	mcu_data[1] = 0x01;
	Motor_NUM(UMI_SPEED_INITIAL*10);
	Motor_SetParam(addr);
}
