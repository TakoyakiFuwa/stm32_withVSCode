#ifndef __UJXS_H__
#define __UJXS_H__
#include "stdint.h"

#define VA_ON   1
#define VA_OFF  0
int8_t JXS_Set(int8_t index,int8_t VA_XX);
int8_t JXS_Get(uint8_t* data);

#endif
