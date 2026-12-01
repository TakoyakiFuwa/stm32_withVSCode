#ifndef __UCAN_H__
#define __UCAN_H__
#include "stdint.h"

void Task_CAN(void *pvParameters);
int8_t CAN_Send8byte(uint32_t can_id,uint8_t data_length,uint8_t *data_8bt);
//int8_t CAN_Receive8byte(uint32_t* can_id,uint8_t *data_8bt);
int8_t CAN_ListenID(uint32_t addr,uint8_t* buff);
void Task_Cmd_CAN(void* pvParameters);

#endif
