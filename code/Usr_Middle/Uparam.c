#include "Uparam.h"
/*  宏定义/全局参数  */
#include "Udef.h"
/*  串口调试  */
#include "Uprintf.h"
/*  flash  */
#include "Uflash.h"

//参数版本，每次修改或者增删时都建议改一下版本号
//避免初始化时在UP_Flash_ReadOut读到错误或未写入过的0xFFFFFFFF
#define PARAM_VISION    0x03

/**
  * @brief  将参数写入Flash中
  */
void UP_Flash_WriteIn(void)
{
    uint8_t addr = 0;
    //写入参数版本
    UFlash_Write(addr++,PARAM_VISION);
    //坐标
        //写入X坐标，单位mm
    for(int i=0;i<6;i++)//UM_X[6]始终是0，是前期调试用遗留下来的，不用处理
    {
        UFlash_Write(addr++, UM_X[i]);
    }
        //写入Y坐标，单位mm
    for(int i=0;i<6;i++)
    {
        UFlash_Write(addr++, UM_Y[i]);
    }
    //功能控制
        //错误报告间隔时间，s，每隔UD_ERR_ReCheck(s)重发一次错误报告
    UFlash_Write(addr++,UD_ERR_ReCheck);
    //CAN地址
        //限位电机XY的CAN地址
    UFlash_Write(addr++, UM_ADDRY);
    UFlash_Write(addr++, UM_ADDRX);
        //机械手控制电路板的地址
    UFlash_Write(addr++, UH_ADDR);
    //电机控制
        //方向修正
    UFlash_Write(addr++, UM_DIRX);
    UFlash_Write(addr++, UM_DIRY);
        //速度-这个项目里都是使用匀速控制的
    UFlash_Write(addr++, UMI_SPEED_CONSTANT);
        //电机复位时每次尝试的距离
        //因为刚上电初始化时不知道电机XY的位置，
        //所以采用多次尝试少量距离的方式返回初始位置
    UFlash_Write(addr++, UM_RESET_DLENGTH);
        //电机细分
    UFlash_Write(addr++, UMI_PRESCALER);
        //um，即*0.001mm，电机步距
    UFlash_Write(addr++, UMI_STEPLENGTH);
        //*0.1°，即18=1.8°，步距角
    UFlash_Write(addr++, UMI_STEP_ANGLE);
}
/**
  * @brief  将参数从Flash读出
  * @retval int8_t 参数是否缺乏更新 0->正常 -1->缺乏更新，写入当前默认参数
  */
int8_t UP_Flash_ReadOut(void)
{
    uint8_t addr = 0;
    //读出版本
    if(UFlash_Read(addr++)!=PARAM_VISION)
    {
        U_Printf("UP_Flash_ReadOut: 参数缺乏更新，写入默认参数 \r\n");
        UP_Flash_WriteIn();
        U_Printf("UP_Flash_ReadOut: 参数写入完成 \r\n");
        return -1;
    }
    //坐标
        //读出X坐标，单位mm
    for(int i=0;i<6;i++)
    {
        UM_X[i] = UFlash_Read(addr++);
    }
        //读出Y坐标，单位mm
    for(int i=0;i<6;i++)
    {
        UM_Y[i] = UFlash_Read(addr++);
    }
    //功能控制
        //错误报告间隔时间，s，每隔UD_ERR_ReCheck(s)重发一次错误报告
    UD_ERR_ReCheck = UFlash_Read(addr++);
    //CAN地址
        //限位电机XY的CAN地址
    UM_ADDRY = UFlash_Read(addr++);
    UM_ADDRX = UFlash_Read(addr++);
        //机械手控制电路板的地址
    UH_ADDR = UFlash_Read(addr++);
    //电机控制
        //方向修正
    UM_DIRX = UFlash_Read(addr++);
    UM_DIRY = UFlash_Read(addr++);
        //速度-这个项目里都是使用匀速控制的
    UMI_SPEED_CONSTANT = UFlash_Read(addr++);
        //电机复位时每次尝试的距离
        //因为刚上电初始化时不知道电机XY的位置，
        //所以采用多次尝试少量距离的方式返回初始位置
    UM_RESET_DLENGTH = UFlash_Read(addr++);
        //电机细分
    UMI_PRESCALER = UFlash_Read(addr++);
        //um，即*0.001mm，电机步距
    UMI_STEPLENGTH = UFlash_Read(addr++);
        //*0.1°，即18=1.8°，步距角
    UMI_STEP_ANGLE = UFlash_Read(addr++);

    return 0;
}

