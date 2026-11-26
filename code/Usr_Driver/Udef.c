#include "Udef.h"
#include "stdint.h"

//测试线程，用于输出接收到的信号如传感器等
int8_t signtask_test = 1;
//正常运行的信号，1正确->运行，其他->急停
int8_t sign_run = 1;
