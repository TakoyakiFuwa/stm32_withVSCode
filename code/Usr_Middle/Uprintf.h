#ifndef __UPRINTF_H__
#define __UPRINTF_H__
#include "stdint.h"

/* 串口1接收缓冲区与标志，定义在Uprintf.c中 */
extern unsigned char rx1_buff[100];
extern volatile uint8_t rx1_isbuff;
extern volatile uint16_t rx1_len;

void U_Putchar(unsigned char _char);
void U_Printf(const char* words,...);
void U_RxStart(void);
int8_t COMMAND(const char *cmd);

#endif

