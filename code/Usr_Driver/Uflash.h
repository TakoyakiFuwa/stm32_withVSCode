#ifndef __UFLASH_H__
#define __UFLASH_H__
#include "stdint.h"

void Init_UFlash(void);
void UFlash_Write(uint32_t addr,uint32_t data);
uint32_t UFlash_Read(uint32_t addr);

#endif
