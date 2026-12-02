#include "Ujxs.h"
/*  OS库  */
#include "FreeRTOS.h"
#include "task.h"
/*  CAN通信  */
#include "Ucan.h"
/*  串口输出  */
#include "Uprintf.h"
/*  宏定义  */
#include "Udef.h"
#include "projdefs.h"


/**
  * @brief  设置一个电磁阀开/关
  * @param  index 取值0x0~0xC
  */
int8_t JXS_Set(int8_t index,int8_t VA_XX)
{
    //取值验证
    if(index>0xC)
    {
        return 0;
    }
    //字符处理
    if(index<0xA)
    {
        index = '0'+index;
    }
    else
    {
        index = 'A'+index-10;
    }
    uint8_t data[8] = {'V','A',index,0,0,0,0,0};
    if(VA_XX==VA_ON)
    {
        data[3] = ' ';
        data[4] = 'O';
        data[5] = 'N';
    }
    else
    {
        data[3] = 'O';
        data[4] = 'F';
        data[5] = 'F';    
    }
    //发送
    CAN_Send8byte(UH_ADDR, 8, data);
    //等待返回值
    uint8_t jxs_data[8];
    uint16_t err_cnt = 0;
    while(CAN_ListenID(UH_ADDR,jxs_data)!=1)
    {
        if(err_cnt++>=300)
        {
            U_Printf("机械手：失联 \r\n");
            sign_jxs_state = 1;
            return 1;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    //返回值比对
    for(int i=0;i<6;i++)
    {
        if(jxs_data[i]!=data[i])
        {
            U_Printf("机械手：返回值异常 \r\n");
            sign_jxs_state = 2;
            return 2;
        }
    }
    sign_jxs_state = 0;
    return 0;
}
/** 
  * @brief  -
  * @retval int8_t 1->失联 0->正常 2->返回值错误
  */
int8_t JXS_Get(uint8_t* data)
{
    uint8_t jxs_data[8];
    uint8_t mcu_data[8] = "READSR";
    CAN_Send8byte(UH_ADDR, 8, mcu_data);
    uint16_t err_cnt = 0;
    while(CAN_ListenID(UH_ADDR, jxs_data)!=1)
    {
        if(err_cnt++>=300)
        {//失联
            sign_jxs_state = 1;
            return 1;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    if(jxs_data[0]!='P'){return 2;}//返回值异常
    if(jxs_data[1]!='H'){return 2;}
    if(jxs_data[2]!='S'){return 2;}
    *data = jxs_data[3];
    sign_jxs_state = 0;
    return 0;
}
