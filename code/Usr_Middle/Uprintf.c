#include "Uprintf.h"
#include <stdarg.h>
#include <stddef.h>
#include "stm32f1xx_hal.h"

/* USART1 句柄，在 Core/Src/main.c 中定义 */
extern UART_HandleTypeDef huart1;

/**
  * @brief  通过串口1发送一个字节（阻塞方式）
  * @param  _char 待发送的字节
  * @retval 无
  */
void U_Putchar(unsigned char _char)
{
    HAL_UART_Transmit(&huart1, (const uint8_t *)&_char, 1U, 100U);
}

/**
  * @brief  发送一段以'\0'结尾的字符串
  * @param  words 要发送的字符串，为空指针时直接返回
  * @retval 无
  */
static void U_SendWords(const char* words)
{
    if (words == NULL)
    {
        return;
    }

    for (uint32_t i = 0; words[i] != '\0'; i++)
    {
        U_Putchar((unsigned char)words[i]);
    }
}

/**
  * @brief  发送一个32位无符号整数（十进制，无前导0）
  * @param  num 要发送的数字，范围 0 ~ 4294967295
  * @retval 无
  * @note   不支持负数，负数会按无符号数打印
  */
static void U_SendNum(uint32_t num)
{
    if (num == 0U)
    {
        U_Putchar('0');
        return;
    }

    /* 求最高位权值：与 num/10 比较，避免 num_length*10 溢出回绕 */
    uint32_t num_length = 1U;
    while (num_length <= (num / 10U))
    {
        num_length *= 10U;
    }

    /* 从高位到低位依次发送 */
    for (; num_length > 0U; num_length /= 10U)
    {
        U_Putchar((unsigned char)((num / num_length) + '0'));
        /* 去掉已经发送的最高位 */
        num %= num_length;
    }
}

/**
  * @brief  把4位数值转换成对应的十六进制字符
  * @param  hex 要转换的数值，只取低4位（0x0 ~ 0xF）
  * @retval 转换后的字符（'0' ~ '9' / 'A' ~ 'F'）
  */
static char HexToChar(uint8_t hex)
{
    hex &= 0x0FU;

    if (hex < 10U)
    {
        return (char)(hex + '0');
    }

    return (char)(hex + 'A' - 10U);
}

/**
  * @brief  发送一个32位整数的十六进制形式（大写，无0x前缀）
  * @param  hex 要发送的数值
  * @retval 无
  * @note   自动去掉高位多余的0，位数补齐到4的倍数，如 0x1F 输出 "1F"
  */
static void U_SendHex(uint32_t hex)
{
    if (hex == 0U)
    {
        U_Putchar('0');
        return;
    }

    /* 统计有效二进制位数（1 ~ 32） */
    int length_num = 0;
    for (uint32_t temp = hex; temp != 0U; temp >>= 1U)
    {
        length_num++;
    }

    /* 位数补齐到4的倍数，保证按半字节对齐 */
    while ((length_num % 4) != 0)
    {
        length_num++;
    }

    /* 从最高半字节开始发送 */
    for (int i = length_num - 4; i >= 0; i -= 4)
    {
        U_Putchar((unsigned char)HexToChar((uint8_t)((hex >> i) & 0x0FU)));
    }
}

/**
  * @brief  发送一个32位整数的二进制形式（带0b前缀，每4位加一个空格）
  * @param  binary 要发送的数值
  * @retval 无
  * @note   如 0x1A 输出 "0b1 1010"
  */
static void U_SendBinary(uint32_t binary)
{
    U_SendWords("0b");

    if (binary == 0U)
    {
        U_Putchar('0');
        return;
    }

    /* 统计有效二进制位数（1 ~ 32） */
    int length_num = 0;
    for (uint32_t temp = binary; temp != 0U; temp >>= 1U)
    {
        length_num++;
    }

    /* 从左到右逐位发送，每4位之间插入一个空格（首位不加） */
    for (int i = length_num - 1; i >= 0; i--)
    {
        if (((i % 4) == 3) && (i != (length_num - 1)))
        {
            U_Putchar(' ');
        }

        U_Putchar((((binary >> i) & 0x1U) != 0U) ? '1' : '0');
    }
}

/**
  * @brief  简易格式化输出（类似printf，不支持宽度/精度修饰符）
  * @param  words 格式字符串
  * @param  ...   可变参数，统一按32位整型/指针读取
  * @retval 无
  * @note   支持的转换符：
  *         %d %D        十进制无符号整数
  *         %s %S        字符串（NULL输出空）
  *         %c %C        单个字符
  *         %x %X %h %H  十六进制（大写，无0x前缀）
  *         %b %B        二进制（带0b前缀）
  *         %%           输出一个'%'
  */
#include "Udef.h"
void U_Printf(const char* words, ...)
{
#ifndef UD_Serial_LOG
    return;
#endif
    if (words == NULL)
    {
        return;
    }

    va_list ap;
    va_start(ap, words);

    for (uint32_t i = 0; words[i] != '\0'; i++)
    {
        if (words[i] != '%')
        {
            U_Putchar((unsigned char)words[i]);
            continue;
        }

        /* 处理'%'后面的转换符 */
        i++;
        switch (words[i])
        {
        /* 十进制整数 */
        case 'D':
        case 'd':
            U_SendNum(va_arg(ap, uint32_t));
            break;

        /* 字符串 */
        case 'S':
        case 's':
            U_SendWords(va_arg(ap, const char*));
            break;

        /* 单个字符 */
        case 'C':
        case 'c':
            U_Putchar((unsigned char)va_arg(ap, int));
            break;

        /* 十六进制 */
        case 'H':
        case 'h':
        case 'X':
        case 'x':
            U_SendHex(va_arg(ap, uint32_t));
            break;

        /* 二进制 */
        case 'B':
        case 'b':
            U_SendBinary(va_arg(ap, uint32_t));
            break;

        /* 转义的百分号 */
        case '%':
            U_Putchar('%');
            break;

        /* 格式串以'%'结尾，输出'%'后结束，避免越界读取 */
        case '\0':
            U_Putchar('%');
            va_end(ap);
            return;

        /* 未知转换符，原样输出，避免吞掉字符 */
        default:
            U_Putchar('%');
            U_Putchar((unsigned char)words[i]);
            break;
        }
    }

    va_end(ap);
}

/* ---------------- 串口1 中断接收 ---------------- */

/* 接收缓冲区：由USART1中断直接写入，收到的数据依次放在这里 */
unsigned char rx1_buff[100];

/* 一帧接收完成标志：IDLE空闲中断（或缓冲区收满）时置1，由应用读取后自行清零 */
volatile uint8_t rx1_isbuff = 0;

/* 最近一帧接收到的字节数，配合rx1_buff使用 */
volatile uint16_t rx1_len = 0;

/**
  * @brief  启动串口1的中断接收（空闲中断方式）
  * @retval 无
  * @note   调用后数据由USART1中断自动写入rx1_buff；
  *         一帧结束（总线空闲）时在回调中把rx1_isbuff置1
  */
void U_RxStart(void)
{
    rx1_len = 0;
    rx1_isbuff = 0;

    /* 只接收 sizeof(rx1_buff)-1 个字节，给结尾的 '\0' 留一个位置，
       否则缓冲区收满时 rx1_buff[Size] 会越界写一个字节 */
    (void)HAL_UARTEx_ReceiveToIdle_IT(&huart1, (uint8_t *)rx1_buff, (uint16_t)(sizeof(rx1_buff) - 1U));
}

/**
  * @brief  串口接收事件回调（IDLE空闲事件 / 接收缓冲区收满）
  * @param  huart 串口句柄
  * @param  Size  本次接收到的字节数
  * @retval 无
  * @note   由USART1中断调用，运行在中断上下文，函数内不要做耗时操作；
  *         可通过HAL_UARTEx_GetRxEventType()区分是IDLE还是收满
  */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart->Instance != USART1)
    {
        return;
    }

    /* 先准备好本帧数据，最后再置标志，避免应用读到写了一半的帧 */
    rx1_buff[Size] = '\0';   /* Size 最大为 sizeof(rx1_buff)-1，不会越界 */
    rx1_len = Size;
    rx1_isbuff = 1;          /* volatile 写，保证上面的数据已写入 */

    /* 重新启动接收，等待下一帧 */
    (void)HAL_UARTEx_ReceiveToIdle_IT(huart, (uint8_t *)rx1_buff, (uint16_t)(sizeof(rx1_buff) - 1U));
}

/**
  * @brief  串口错误回调（溢出 / 噪声 / 帧错误）
  * @param  huart 串口句柄
  * @retval 无
  * @note   出错时HAL会终止本次接收，这里重新启动，避免串口收不到数据
  */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART1)
    {
        return;
    }

    (void)HAL_UARTEx_ReceiveToIdle_IT(huart, (uint8_t *)rx1_buff, (uint16_t)(sizeof(rx1_buff) - 1U));
}
/**
  * @brief  比较串口接收到的指令与cmd是否一致
  * @param  cmd 预设指令
  * @retval 1一致，0不一致
  */
int8_t COMMAND(const char *cmd)
{
    for(int i=0;cmd[i]!='\0';i++)
    {
        if(rx1_buff[i]!=cmd[i])
        {
            return 0;
        }
    }
    return 1;
}