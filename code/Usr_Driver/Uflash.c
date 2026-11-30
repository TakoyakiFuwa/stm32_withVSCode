#include "Uflash.h"
/*  STM32库  */
#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_flash.h"
#include "stm32f1xx_hal_flash_ex.h"
/*  宏定义  */
#include "Udef.h"
/*  串口打印  */
#include "Uprintf.h"

/*
 * 参数保存区
 * STM32F103C8T6 的 Flash 共 64KB，每页 1KB。
 * 这里使用最后一页 0x0800FC00 ~ 0x0800FFFF 保存掉电参数，
 * 同时 STM32F103XX_FLASH.ld 中 FLASH 长度已改为 63K，
 * 防止程序代码增长后占用这一页。
 *
 * 注意：读写地址必须 4 字节对齐，且落在本页范围内。
 * 同一页内可以保存多个参数，例如：
 *   UFlash_Write(UFLASH_PAGE_ADDR + 0x00U, 参数1);
 *   UFlash_Write(UFLASH_PAGE_ADDR + 0x04U, 参数2);
 *   uint32_t p1 = UFlash_Read(UFLASH_PAGE_ADDR + 0x00U);
 * 未使用过的Flash读出为0xFFFFFFFF，应用层可据此判断是否需要写入默认值。
 */
#define UFLASH_PAGE_ADDR    0x0800FC00UL
#define UFLASH_PAGE_SIZE    0x400UL
#define UFLASH_PAGE_END     (UFLASH_PAGE_ADDR + UFLASH_PAGE_SIZE - 1UL)

/*
 * 参数页的RAM缓存
 * STM32F1 的 Flash 只能整页擦除，而擦除会把同页的其他参数一起清掉。
 * 所以这里在RAM里维护一份整页的影子，写参数时先改影子，
 * 需要擦除时用影子把整页重新写回去，这样同页的多个参数互不影响。
 */
static uint32_t uflash_cache[UFLASH_PAGE_SIZE / 4U];
/* 缓存是否已经从Flash加载过 */
static uint8_t uflash_ready = 0U;
/* Flash正在写入的标志：防止多个线程同时操作Flash */
static volatile uint8_t uflash_busy = 0U;

/* 检查地址是否合法：4字节对齐，且在参数页内 */
static uint8_t UFlash_AddrValid(uint32_t addr);
/* 把整页Flash读进RAM缓存 */
static void UFlash_LoadPage(void);
/* 把RAM缓存写回Flash（按需擦除） */
static HAL_StatusTypeDef UFlash_SavePage(void);

/**
  * @brief  Flash初始化
  * @note   把参数页的内容读入RAM缓存，之后读写都基于这份缓存。
  *         函数里只用到指针读Flash，不需要解锁。
  */
void Init_UFlash(void)
{
    UFlash_LoadPage();
    U_Printf("Init_UFlash: Flash初始化完成 \r\n");
}
/**
  * @brief  向Flash内部写入数据
  * @param  addr 写入的地址，必须4字节对齐且在UFLASH_PAGE_ADDR~UFLASH_PAGE_END内
  * @param  data 要写入的数据
  * @note   写入是“写透”方式：先更新RAM缓存，再按需擦除/编程Flash；
  *         如果新数据和缓存里的值相同，则直接返回，不产生Flash操作。
  *         同页的其他参数会从缓存里一起恢复，不会被擦掉。
  */
void UFlash_Write(uint32_t addr,uint32_t data)
{
    uint32_t index;
    addr*=4;
    addr+=UFLASH_PAGE_ADDR;
    if (UFlash_AddrValid(addr) == 0U)
    {
        U_Printf("[FLASH]写入地址0x%H无效(要求4字节对齐且在0x%H~0x%H内) \r\n",
                 addr,
                 (uint32_t)UFLASH_PAGE_ADDR,
                 (uint32_t)UFLASH_PAGE_END);
        return;
    }

    /* 上一次写入还没结束，本次直接放弃，避免破坏Flash内容 */
    if (uflash_busy != 0U)
    {
        U_Printf("[FLASH]上一次写入未结束，本次写入0x%H被忽略 \r\n", addr);
        return;
    }
    uflash_busy = 1U;

    /* 首次使用时自动加载，调用者即使不调Init_UFlash也不会读错数据 */
    if (uflash_ready == 0U)
    {
        UFlash_LoadPage();
    }

    index = (addr - UFLASH_PAGE_ADDR) / 4U;
    if (uflash_cache[index] != data)
    {
        uflash_cache[index] = data;
        if (UFlash_SavePage() != HAL_OK)
        {
            /* 写入失败时重新读一次Flash，保证缓存和实际存储一致 */
            UFlash_LoadPage();
        }
    }

    uflash_busy = 0U;
}
/**
  * @brief  从Flash读取数据
  * @param  addr 读取的地址，必须4字节对齐且在UFLASH_PAGE_ADDR~UFLASH_PAGE_END内
  * @retval uint32_t 读取到的数据，地址非法时返回0xFFFFFFFF
  * @note   数据来自RAM缓存（Init_UFlash时已从Flash加载），未初始化时会自动加载
  */
uint32_t UFlash_Read(uint32_t addr)
{
    addr*=4;
    addr+=UFLASH_PAGE_ADDR;
    if (UFlash_AddrValid(addr) == 0U)
    {
        U_Printf("[FLASH]读取地址0x%H无效(要求4字节对齐且在0x%H~0x%H内) \r\n",
                 addr,
                 (uint32_t)UFLASH_PAGE_ADDR,
                 (uint32_t)UFLASH_PAGE_END);
        return 0xFFFFFFFFU;
    }

    if (uflash_ready == 0U)
    {
        UFlash_LoadPage();
    }

    return uflash_cache[(addr - UFLASH_PAGE_ADDR) / 4U];
}
/**
  * @brief  检查地址是否落在参数页内并且4字节对齐
  * @param  addr 待检查的地址
  * @retval 1 合法，0 非法
  */
static uint8_t UFlash_AddrValid(uint32_t addr)
{
    if ((addr & 0x3U) != 0U)
    {
        return 0U;
    }
    if (addr < UFLASH_PAGE_ADDR)
    {
        return 0U;
    }
    if (addr > (UFLASH_PAGE_ADDR + UFLASH_PAGE_SIZE - 4U))
    {
        return 0U;
    }
    return 1U;
}
/**
  * @brief  把整页Flash读入RAM缓存
  */
static void UFlash_LoadPage(void)
{
    uint32_t i;

    for (i = 0U; i < (UFLASH_PAGE_SIZE / 4U); i++)
    {
        uflash_cache[i] = *(__IO uint32_t *)(UFLASH_PAGE_ADDR + (i * 4U));
    }
    uflash_ready = 1U;
}
/**
  * @brief  把RAM缓存写回Flash
  * @retval HAL_OK 成功，其他值失败
  * @note   Flash只能把1写成0，如果某个字需要把0变成1，就必须先整页擦除；
  *         擦除后用缓存把整页重新写回去，因此同页的其他参数不会丢失。
  *         所有操作都使用HAL库函数，不直接操作Flash寄存器。
  */
static HAL_StatusTypeDef UFlash_SavePage(void)
{
    FLASH_EraseInitTypeDef erase = {0};
    uint32_t page_error = 0xFFFFFFFFU;
    uint32_t offset;
    uint32_t addr;
    uint32_t old_data;
    uint32_t new_data;
    uint8_t need_erase = 0U;
    HAL_StatusTypeDef ret;

    /* 先检查是否有“0变1”的字：这种数据无法直接编程，需要整页擦除 */
    for (offset = 0U; offset < UFLASH_PAGE_SIZE; offset += 4U)
    {
        new_data = uflash_cache[offset / 4U];
        if (new_data == 0xFFFFFFFFU)
        {
            continue;
        }
        old_data = *(__IO uint32_t *)(UFLASH_PAGE_ADDR + offset);
        if ((old_data & new_data) != new_data)
        {
            need_erase = 1U;
            break;
        }
    }

    if (HAL_FLASH_Unlock() != HAL_OK)
    {
        U_Printf("[FLASH]解锁失败 \r\n");
        return HAL_ERROR;
    }

    if (need_erase != 0U)
    {
        erase.TypeErase = FLASH_TYPEERASE_PAGES;
        erase.PageAddress = UFLASH_PAGE_ADDR;
        erase.NbPages = 1U;

        ret = HAL_FLASHEx_Erase(&erase, &page_error);
        if (ret != HAL_OK)
        {
            U_Printf("[FLASH]擦除失败 页地址=0x%H 返回=%d 错误码=0x%H \r\n",
                     (uint32_t)UFLASH_PAGE_ADDR, (uint32_t)ret, HAL_FLASH_GetError());
            (void)HAL_FLASH_Lock();
            return ret;
        }
    }

    /* 把缓存里所有非空的数据写进Flash */
    for (offset = 0U; offset < UFLASH_PAGE_SIZE; offset += 4U)
    {
        new_data = uflash_cache[offset / 4U];
        if (new_data == 0xFFFFFFFFU)
        {
            continue;
        }

        addr = UFLASH_PAGE_ADDR + offset;
        old_data = *(__IO uint32_t *)addr;
        if (old_data == new_data)
        {
            /* 已经是目标值，不用再编程，减少Flash磨损 */
            continue;
        }

        ret = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, addr, (uint64_t)new_data);
        if (ret != HAL_OK)
        {
            U_Printf("[FLASH]写入失败 地址=0x%H 返回=%d 错误码=0x%H \r\n",
                     addr, (uint32_t)ret, HAL_FLASH_GetError());
            (void)HAL_FLASH_Lock();
            return ret;
        }
    }

    (void)HAL_FLASH_Lock();
    return HAL_OK;
}
