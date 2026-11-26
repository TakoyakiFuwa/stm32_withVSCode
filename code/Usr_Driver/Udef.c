#include "Udef.h"
#include "stdint.h"

//测试线程，用于输出接收到的信号如传感器等
int8_t signtask_test = 1;
//正常运行的信号，1正确->运行，其他->急停 该信号变化时不会改变其他所有的状态位
int8_t sign_run = 1;
//传送带状态：
// 		0 当前运行完成，等待其他设备
//		1 正在运行中
//		2 传送带阻塞
int8_t sign_belt1_state = 1;
int8_t sign_belt2_state = 1;
