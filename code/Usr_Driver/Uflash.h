#ifndef __UFLASH_H__
#define __UFLASH_H__
#include "stdint.h"

void Init_UFlash(void);
/**
  * @brief  向Flash内部写入数据
  * @param  addr 写入的地址，0~255
  * @param  data 要写入的数据
  */
void UFlash_Write(uint32_t addr,uint32_t data);
/**
  * @brief  从Flash读取数据
  * @param  addr 读取的地址，0~255
  * @retval uint32_t 读取到的数据，地址非法时返回0xFFFFFFFF
  * @note   数据来自RAM缓存（Init_UFlash时已从Flash加载），未初始化时会自动加载
  */
uint32_t UFlash_Read(uint32_t addr);

#endif
