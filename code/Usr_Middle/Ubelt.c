#include "Ubelt.h"
/*  底层驱动库  */
#include "Udef.h"
#include "Uinput.h"

/*  流程：
 *  最开始状态：传送带停止，传感器无输入，气缸无输出
 *	传送带运行：直到 盒子1到达传感器2 盒子2到达传感器1 -> 启用气缸1夹住盒子2
 *
 */

/**
  * @brief  传送带1运行逻辑
  * @param  void
  * @retval -1 强制退出
  *			0 正常工作
  *			1 传感器异常或传送带上有盒子未清理
  *			2 
  */
int8_t Ubelt1(void)
{
	//初始状态，所有相关内容清零
		//传送带停止
	UD_BELT1_SET(UD_OFF);
		//气缸复位
	UD_B1_SetCYL1(UD_OFF);
	UD_B1_SetCYL2(UD_OFF);
	UD_B1_SetCYL3(UD_OFF);
	UD_B1_SetCYL4(UD_OFF);
		//传感器
	if(sign_b1_sen1!=0 || sign_b1_sen2!=0 || sign_b1_sen3!=0 || sign_b1_sen4!=0)
	{
		return 1; //传感器异常或传送带上有盒子未清理
	}
	//盒子1到达传感器2 盒子2到达传感器1
	while(sign_b1_sen1!=1&&sign_b1_sen2!=1)
	{
		vTaskDelay(pdMS_TO_TICKS(50));
		if(sign_run!=1)
		{
			return -1;
		}
	}
		//启用气缸1夹住盒子2
	UD_B1_SetCYL1(UD_ON);
	vTaskDelay();



	//正常运行结束退出
	return 0;
}