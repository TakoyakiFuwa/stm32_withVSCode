#include "Ucan.h"
/*  STM32库  */
#include "projdefs.h"
#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_can.h"
/*  OS库  */
#include "FreeRTOS.h"
#include "task.h"
/*  定义库  */
#include "Udef.h"
/*  Printf  */
#include "UPrintf.h"

/* CAN 句柄，在 Core/Src/main.c 中定义 */
extern CAN_HandleTypeDef hcan;
/* CAN 是否已经配置并启动：过滤器配置和 HAL_CAN_Start() 只需要做一次 */
static uint8_t can_started = 0;
//can的自定义缓冲区
uint8_t can_buff[5][9];
#define CANID_MOTOR1    0
#define CANID_MOTOR2    1
#define CANID_JXS       2
#define CANID_OTHER     3


//启动CAN
static HAL_StatusTypeDef CAN_Start(void);
//打印错误信息
static void CAN_PrintDiag(const char *step, HAL_StatusTypeDef ret);
/**
  *@brief CAN通信初始化
  */
void Init_CAN(void)
{
    CAN_Start();
}
/**
  * @brief  配置CAN过滤器并启动CAN
  * @retval HAL_OK 成功，其他值失败
  * @note   CAN 必须先 HAL_CAN_Start() 才能调用 HAL_CAN_AddTxMessage() 发送；
  *         过滤器只影响接收，这里配置成接收全部报文(FIFO0)，方便后续调试
  */
static HAL_StatusTypeDef CAN_Start(void)
{
    CAN_FilterTypeDef filter = {0};
    HAL_StatusTypeDef ret;

    /*已经处于工作状态，不用再启动*/
    if (hcan.State == HAL_CAN_STATE_LISTENING)
    {
        return HAL_OK;
    }

    /*上一次启动失败会把状态改成ERROR/SLEEP，HAL状态机不会自动恢复；
      这里重新初始化一次，保证每秒都能重试，而不是永远停在ERROR状态*/
    if ((hcan.State == HAL_CAN_STATE_ERROR) || (hcan.State == HAL_CAN_STATE_SLEEP_ACTIVE))
    {
        ret = HAL_CAN_Init(&hcan);
        if (ret != HAL_OK)
        {
            CAN_PrintDiag("重新初始化失败", ret);
            return ret;
        }
    }
    filter.FilterBank = 0;                              /*过滤器组0*/
    filter.FilterMode = CAN_FILTERMODE_IDMASK;          /*标识符屏蔽位模式*/
    filter.FilterScale = CAN_FILTERSCALE_32BIT;         /*32位过滤器*/
    /*32位屏蔽位模式下：ID和屏蔽位全0表示“不比较任何位”，标准帧和扩展帧都会收进FIFO0。
      本驱动的发送接口只用扩展帧；若只想收扩展帧，把FilterIdLow和FilterMaskIdLow的
      IDE位(bit2)都置1(即0x0004)，屏蔽位再按需放开要比较的ID位即可*/
    filter.FilterIdHigh = 0x0000;                       /*ID全0*/
    filter.FilterIdLow = 0x0000;
    filter.FilterMaskIdHigh = 0x0000;                   /*屏蔽位全0：不比较任何位，接收全部*/
    filter.FilterMaskIdLow = 0x0000;
    filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;     /*匹配的报文进FIFO0*/
    filter.FilterActivation = ENABLE;
    filter.SlaveStartFilterBank = 14;                   /*单CAN只用不到，按CubeMX默认值填*/

    ret = HAL_CAN_ConfigFilter(&hcan, &filter);
    if (ret != HAL_OK)
    {
        CAN_PrintDiag("配置过滤器失败", ret);
        return ret;
    }

    /*退出初始化模式，进入正常工作状态*/
    ret = HAL_CAN_Start(&hcan);
    if (ret != HAL_OK)
    {
        CAN_PrintDiag("启动失败", ret);
        return ret;
    }

    CAN_PrintDiag("启动成功", ret);
    return HAL_OK;
}
/**
  * @brief  打印CAN启动/发送失败时的关键信息
  * @param  step 当前执行到哪一步
  * @param  ret  HAL 函数返回值
  * @retval 无
  * @note   错误码含义(HAL_CAN_ERROR_xxx)：
  *         0x20000 超时：清INRQ后INAK一直不清零，最常见原因是CAN_RX被拉低/悬空；
  *         0x80000 状态不对：CAN 不在 READY 状态(未初始化或已被启动过)
  */
static void CAN_PrintDiag(const char *step, HAL_StatusTypeDef ret)
{
    U_Printf("[CAN]%s 返回=%d 状态=%d 错误码=0x%H MCR=0x%H MSR=0x%H ESR=0x%H TSR=0x%H BTR=0x%H \r\n",
             step,
             (uint32_t)ret,
             (uint32_t)hcan.State,
             hcan.ErrorCode,
             (uint32_t)hcan.Instance->MCR,
             (uint32_t)hcan.Instance->MSR,
             (uint32_t)hcan.Instance->ESR,
             (uint32_t)hcan.Instance->TSR,
             (uint32_t)hcan.Instance->BTR);
}
/**
  *@brief  通过CAN接口发送一帧数据（扩展数据帧，29位ID）
  *@param  can_id: 扩展帧ID，范围 0x00000000 ~ 0x1FFFFFFF
  *@param  data_length: 数据长度(DLC)，0~8，超过8按8处理
  *@param  data_8bt: 待发送数据，缓冲区至少8字节（这版HAL会固定读满8字节）
  *@retval HAL_OK 已写入发送邮箱，HAL_ERROR 失败
  *@note   报文放进空闲发送邮箱后立刻返回，不等待总线发送完成；
  *         本接口只发扩展帧(IDE=CAN_ID_EXT)，接收端的过滤器/解析要按29位ID处理
  */
int8_t CAN_Send8byte(uint32_t can_id,uint8_t data_length,uint8_t *data_8bt)
{
    CAN_TxHeaderTypeDef tx_header = {0};
    /*这版HAL的HAL_CAN_AddTxMessage()会无条件读取data[4]~data[7]，
      所以缓冲区必须给足8字节，否则会越界读栈上数据*/
    uint32_t tx_mailbox = 0;
    HAL_StatusTypeDef ret;

    /*扩展帧ID只有29位，超范围直接报错，避免静默截断后发到另一个ID上*/
    if (can_id > 0x1FFFFFFFU)
    {
        U_Printf("CAN_Send8byte:ID=0x%H 超出扩展帧范围(最大0x1FFFFFFF) \r\n", can_id);
        return HAL_ERROR;
    }

    /*经典CAN一帧最多8字节，超过8会让硬件写入非法DLC，这里直接截到8*/
    if (data_length > 8U)
    {
        data_length = 8U;
    }
    /*第一次调用时启动CAN：未启动的CAN不能发送，HAL_CAN_AddTxMessage会直接返回错误*/
    if (can_started == 0U)
    {
        if (CAN_Start() != HAL_OK)
        {
            /*失败原因已由CAN_Start()打印，这里只提示排查方向*/
            U_Printf("CAN_SendHELLO:CAN启动失败,请检查CAN收发器供电/CAN_RX是否被拉低 \r\n");
            return HAL_ERROR;
        }
        can_started = 1U;
    }

    /*扩展数据帧：29位ID放在ExtId里，StdId不用（填0），IDE必须选CAN_ID_EXT*/
    tx_header.StdId = 0U;
    tx_header.ExtId = can_id;
    tx_header.IDE = CAN_ID_EXT;
    tx_header.RTR = CAN_RTR_DATA;
    tx_header.DLC = data_length;
    tx_header.TransmitGlobalTime = DISABLE;

    ret = HAL_CAN_AddTxMessage(&hcan, &tx_header, data_8bt, &tx_mailbox);
    if (ret != HAL_OK)
    {
        CAN_PrintDiag("写入发送邮箱失败", ret);
        return HAL_ERROR;
    }

    return HAL_OK;
}
/**
  *@brief  通过can接口接收数据
  *@param  can_id: 接收到的ID（扩展帧返回29位ExtId，标准帧返回11位StdId）
  *@param  data_8bt: 接收到的8bytes数据，缓冲区至少8字节，不足8字节的帧其余字节补0
  *@retval int8_t: 接收到的数据数量(DLC)，没接收到就返回0，出错返回-1
  *@note   非阻塞：FIFO0里没有报文时立刻返回0，不会卡住调用者；
  *         过滤器在CAN_Start()里已经配置成“接收全部报文进FIFO0”，所以这里只读FIFO0；
  *         本驱动的发送接口只用扩展帧，正常情况下收到的也是扩展帧(ID=ExtId)；
  *         若总线上还混有标准帧，标准帧会按11位StdId返回，调用者可自行按ID区分；
  *         一帧读完HAL会把对应邮箱从FIFO里释放掉，不会阻塞
  */
int8_t CAN_Receive8byte(uint32_t* can_id,uint8_t *data_8bt)
{
    CAN_RxHeaderTypeDef rx_header = {0};
    HAL_StatusTypeDef ret;
    uint8_t i;

    /*入参保护：HAL不会检查空指针，这里先挡一下*/
    if ((can_id == NULL) || (data_8bt == NULL))
    {
        return -1;
    }

    /*第一次调用时启动CAN：未启动的CAN状态下HAL_CAN_GetRxMessage会直接返回错误*/
    if (can_started == 0U)
    {
        if (CAN_Start() != HAL_OK)
        {
            /*失败原因已由CAN_Start()打印，这里只提示排查方向*/
            U_Printf("CAN_Receive8byte:CAN启动失败,请检查CAN收发器供电/CAN_RX是否被拉低 \r\n");
            return -1;
        }
        can_started = 1U;
    }

    /*查询FIFO0里待处理报文数量：为0说明没收到数据，直接返回0*/
    if (HAL_CAN_GetRxFifoFillLevel(&hcan, CAN_RX_FIFO0) == 0U)
    {
        return 0;
    }

    /*从FIFO0取一帧，HAL会把8个数据字节全部写进data_8bt，并自动释放该邮箱*/
    ret = HAL_CAN_GetRxMessage(&hcan, CAN_RX_FIFO0, &rx_header, data_8bt);
    if (ret != HAL_OK)
    {
        CAN_PrintDiag("读取接收FIFO失败", ret);
        return -1;
    }

    /*扩展帧用ExtId，标准帧用StdId*/
    if (rx_header.IDE == CAN_ID_EXT)
    {
        *can_id = rx_header.ExtId;
    }
    else
    {
        *can_id = rx_header.StdId;
    }

    /*遥控帧(RTR)没有数据段，缓冲区清零后返回0*/
    if (rx_header.RTR == CAN_RTR_REMOTE)
    {
        for (i = 0U; i < 8U; i++)
        {
            data_8bt[i] = 0U;
        }
        return 0;
    }

    /*HAL固定读了8字节，这里把DLC之外的多余字节清零，避免调用者用到脏数据*/
    for (i = rx_header.DLC; i < 8U; i++)
    {
        data_8bt[i] = 0U;
    }

    /*rx_header.DLC已被HAL裁剪到0~8，可以直接作为收到的字节数返回*/
    return (int8_t)rx_header.DLC;
}
/**
  * @brief  CAN监听某个ID
  * @retval 0->没监听到 1->监听到了
  */
int8_t CAN_ListenID(uint32_t addr,uint8_t* buff)
{
    uint8_t canid = 0;
//    switch(addr)
//    {
//        case UM_ADDRX:canid=CANID_MOTOR1;break;
//        case UM_ADDRY:canid=CANID_MOTOR2;break;
//        case UH_ADDR:canid=CANID_JXS;break;
//        default:canid=CANID_OTHER;break;
//    }
    if(addr==UM_ADDRX){canid=CANID_MOTOR1;}
    else if(addr==UM_ADDRY){canid=CANID_MOTOR2;}
    else if(addr==UH_ADDR){canid=CANID_JXS;}
    else{canid=CANID_OTHER;}
    if(can_buff[canid][8]==1)
    {
        for(int i=0;i<8;i++)
        {
            buff[i] = can_buff[canid][i];
        }
        can_buff[canid][8] = 0;
        return 1;
    }
    return 0;
}
/**
  * @brief  专门用于监听CAN的线程
  */
void Task_Cmd_CAN(void* pvParameters)
{   
    int8_t temp = 0;
    uint32_t temp_can_id = 0 ;
    uint8_t temp_can_datas[8];
    while(1)
    {
        vTaskDelay(pdMS_TO_TICKS(10));
        temp = CAN_Receive8byte(&temp_can_id,temp_can_datas);
        if(temp==0)
        {
            continue;
        }
        //对接收到的内容进行处理
        if(temp_can_id==UM_ADDRX)
        {
            for(int j=0;j<8;j++)
            {can_buff[CANID_MOTOR1][j]=temp_can_datas[j];}
            can_buff[CANID_MOTOR1][8] = 1;
        }
        else if(temp_can_id==UM_ADDRY)
        {
            for(int j=0;j<8;j++)
            {can_buff[CANID_MOTOR2][j]=temp_can_datas[j];}
            can_buff[CANID_MOTOR2][8] = 1;
        }
        else if(temp_can_id==UH_ADDR)
        {
            for(int j=0;j<8;j++)
            {can_buff[CANID_JXS][j]=temp_can_datas[j];}
            can_buff[CANID_JXS][8] = 1;
        }
        else
        {
            for(int j=0;j<8;j++)
            {can_buff[CANID_OTHER][j]=temp_can_datas[j];}
            can_buff[CANID_OTHER][8] = 1;
        }
        //复位标志位
        temp=0;
    }
}





