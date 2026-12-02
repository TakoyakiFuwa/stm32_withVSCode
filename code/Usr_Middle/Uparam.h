#ifndef __UPARAM_H__
#define __UPARAM_H__
#include "stdint.h"

/**
  * @brief  将参数写入Flash中
  */
void UP_Flash_WriteIn(void);
/**
  * @brief  将参数从Flash读出
  * @retval int8_t 参数是否缺乏更新 0->正常 -1->缺乏更新，写入当前默认参数
  */
int8_t UP_Flash_ReadOut(void);

#endif
