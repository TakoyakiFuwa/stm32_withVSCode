#include "Uerror.h"
/*  宏定义库  */
#include "Udef.h"
/*  中间层  */
#include "Uprintf.h"


/**
  * @brief  打印传送带错误信息
  */
static void ErrLog_Belt(int8_t belt_index)
{
    int8_t state = 0;
    if(belt_index==1){state=sign_belt1_state;}
    else{state=sign_belt2_state;}
    U_Printf("Belt%d[%d]:",belt_index,state);
    switch(state)
    {
        case 0:U_Printf("当前运行完成，正在等待其他设备 \r\n");break;
        case 1:U_Printf("正在运行中 \r\n");break;
        case 2:U_Printf("传送带阻塞，或工作区有盒子未清理 \r\n");break;
        case 3:U_Printf("处理超时，可能缺少盒子输入 \r\n");break;
        case 4:U_Printf("从未启用，或正在开启新一轮循环 \r\n");break;
        case -1:U_Printf("急停退出 \r\n");break;
    }
}
/**
  * @brief  传送带异常
  */
//传送带状态：
// 		0 当前运行完成，等待其他设备
//		1 正在运行中
//		2 传送带阻塞
//      3 处理超时->可能缺少盒子
//      4 从未启用 或开启新一轮循环
void Err_Belt(void)
{
    //串口输出调试信息
#ifdef UD_Serial_LOG
    U_Printf("传送带异常 \r\n");
    ErrLog_Belt(1);
    ErrLog_Belt(2);
#endif
    //其他内容等屏幕驱动写好了再处理

}
