#include "Udef.h"
#include "stdint.h"

/*
 *      当前运行状态
 */
//正常运行的信号，1正确->运行，其他->急停 该信号变化时不会改变其他所有的状态位
//			2->Start/Stop按钮控制
//			3->传送带异常
//          4->电机异常
//          5->机械手异常
int8_t sign_run = 2;

/*
 *      状态量
 */
/* 传送带状态 */
// 		0 当前运行完成，等待其他设备
//		1 正在运行中
//		2 传送带阻塞
//      3 处理超时->可能缺少盒子
//      4 从未启用 或开启新一轮循环
int8_t sign_belt1_state = 4;
int8_t sign_belt2_state = 4;
/* 电机通信状态 */
//      0 当前无指令
//      1 失联
//      2 电机报错次数过多
//      3 电机无法复位
int8_t sign_motor_state = 0;
uint8_t err_motor_addr = 0;
/* 机械手状态 */
//0->正常 1->失联 2->返回值错误
int8_t sign_jxs_state = 0;

/*
 *      坐标
 */
//单位mm
int16_t UM_X[7] = {30,30,30,40,40,40,0};    //调试用
int16_t UM_Y[7] = {30,40,50,50,40,30,0};
//int16_t UM_X[7] = {80,80,80,170,170,170,0};
//int16_t UM_Y[7] = {72,162,252,252,162,72,0};

/*
 *      功能控制
 */
//错误报告间隔时间
uint8_t UD_ERR_ReCheck=20;   //s，每隔UD_ERR_ReCheck(s)重发一次错误报告

/*
 *      CAN地址
 */
//限位电机XY的CAN地址
uint32_t UM_ADDRY = 0x03;   
uint32_t UM_ADDRX = 0x05;
//机械手控制电路板的地址
uint32_t UH_ADDR = 0x56;

/*
 *      电机控制
 */
//方向修正
int8_t UM_DIRX =    1;
int8_t UM_DIRY =    -1;
//速度-这个项目里都是使用匀速控制的
uint16_t UMI_SPEED_CONSTANT = 30;
//电机复位时每次尝试的距离
//因为刚上电初始化时不知道电机XY的位置，
//所以采用多次尝试少量距离的方式返回初始位置
int16_t UM_RESET_DLENGTH = 5;   
//电机细分
int16_t UMI_PRESCALER = 2;
//um，即*0.001mm，电机步距
int16_t UMI_STEPLENGTH = 48; 
//*0.1°，即18=1.8°，步距角
int16_t UMI_STEP_ANGLE = 18;     
    


