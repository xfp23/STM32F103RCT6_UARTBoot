#include "Bsp_flash.h"
#include "main.h"
#include <string.h>

/* ============================================================================
 *  内部工具
 * ==========================================================================*/
static int prv_InRange(uint32_t addr, size_t len, uint32_t start, uint32_t end)
{
    if (addr < start || addr >= end) return 0;
    if (len > (size_t)(end - addr))  return 0;
    return 1;
}

/* 底层: 擦除连续若干页 (addr 必须页对齐, 已做范围检查) */
static int prv_ErasePages(uint32_t addr, uint32_t pages)
{
    FLASH_EraseInitTypeDef ei;
    uint32_t page_err = 0xFFFFFFFFu;
    HAL_StatusTypeDef st;

    ei.TypeErase   = FLASH_TYPEERASE_PAGES;
    ei.Banks       = FLASH_BANK_1;
    ei.PageAddress = addr;
    ei.NbPages     = pages;

    HAL_FLASH_Unlock();
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_PGERR | FLASH_FLAG_WRPERR);
    st = HAL_FLASHEx_Erase(&ei, &page_err);
    HAL_FLASH_Lock();

    if (st != HAL_OK || page_err != 0xFFFFFFFFu) return -1;

    /* 校验: 全部为0xFF */
    const uint32_t *p = (const uint32_t *)addr;
    uint32_t words = (pages * FLASH_PAGE_SIZE_BYTES) / 4u;
    for (uint32_t i = 0; i < words; i++)
    {
        if (p[i] != 0xFFFFFFFFu) return -1;
    }
    return 0;
}

/* 底层: 半字编程 (调用者已做范围检查) */
static int prv_Program(uint32_t addr, const uint8_t *data, size_t len)
{
    size_t i;

    if (len == 0u) return 0;
    if (data == NULL) return -1;
    if (addr & 0x1u)  return -1;                 /* 半字对齐 */

    /* 写前检查: 目标必须已擦除 (含奇数长度补的最后1字节) */
    size_t padded = (len + 1u) & ~(size_t)1u;
    for (i = 0; i < padded; i += 2u)
    {
        if (*(volatile uint16_t *)(addr + i) != 0xFFFFu) return -1;
    }

    HAL_FLASH_Unlock();
   __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_PGERR | FLASH_FLAG_WRPERR);

    for (i = 0; i < len; i += 2u)
    {
        uint16_t hw = data[i];
        hw |= (uint16_t)(((i + 1u) < len ? data[i + 1u] : 0xFFu) << 8);

        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, addr + i, hw) != HAL_OK)
        {
            HAL_FLASH_Lock();
            return -1;
        }
    }
    HAL_FLASH_Lock();

    /* 回读校验 */
    if (memcmp((const void *)addr, data, len) != 0) return -1;
    return 0;
}

/* ============================================================================
 *  API
 * ==========================================================================*/
void Bsp_Flash_Init(void)
{
    HAL_FLASH_Lock();
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_PGERR | FLASH_FLAG_WRPERR);
}

int Bsp_Flash_ReadDflash(uint8_t sector, uint8_t *buf, size_t len)
{
    if (buf == NULL || sector >= DFLASH_SECTOR_CNT || len > DFLASH_SECTOR_SIZE) return -1;

    memcpy(buf, (const void *)(DFLASH_BASE + (uint32_t)sector * DFLASH_SECTOR_SIZE), len);
    return 0;
}

int Bsp_Flash_WriteDflash(uint8_t sector, const uint8_t *data, size_t len)
{
    uint32_t addr;

    if (data == NULL || sector >= DFLASH_SECTOR_CNT || len > DFLASH_SECTOR_SIZE) return -1;

    addr = DFLASH_BASE + (uint32_t)sector * DFLASH_SECTOR_SIZE;

    if (prv_ErasePages(addr, 1u) != 0) return -1;
    return prv_Program(addr, data, len);
}

int Bsp_Flash_ReadPflash(uint32_t addr, uint8_t *buf, size_t len)
{
    if (buf == NULL) return -1;
    if (!prv_InRange(addr, len, DFLASH_BASE, FLASH_END_ADDR)) return -1;

    memcpy(buf, (const void *)addr, len);
    return 0;
}

int Bsp_Flash_WritePflash(uint32_t addr, const uint8_t *data, size_t len)
{
    if (data == NULL) return -1;
    if (!prv_InRange(addr, len, APP_FLASH_START, APP_FLASH_END)) return -1;

    return prv_Program(addr, data, len);
}

int Bsp_Flash_EraseBlock(uint8_t block)
{
    if (block != 0u) return -1;           /* 本芯片只有 1 个块 */
    return Bsp_Flash_EraseApp();
}

int Bsp_Flash_EraseApp(void)
{
    return prv_ErasePages(APP_FLASH_START,
                          (APP_FLASH_END - APP_FLASH_START) / FLASH_PAGE_SIZE_BYTES);
}

int Bsp_Flash_Erase(uint32_t addr, size_t len)
{
    uint32_t pages;

    if (len == 0u) return 0;
    if (addr % FLASH_PAGE_SIZE_BYTES) return -1;
    if (!prv_InRange(addr, len, DFLASH_BASE, FLASH_END_ADDR)) return -1; /* 禁止擦 boot */

    pages = (uint32_t)((len + FLASH_PAGE_SIZE_BYTES - 1u) / FLASH_PAGE_SIZE_BYTES);
    if (addr + pages * FLASH_PAGE_SIZE_BYTES > FLASH_END_ADDR) return -1;

    return prv_ErasePages(addr, pages);
}

int Bsp_Flash_EraseSect(uint8_t block, uint32_t sect)
{
    uint32_t addr;

    if (block != 0u || sect >= FLASH_PAGE_COUNT) return -1;

    addr = FLASH_BASE_ADDR + sect * FLASH_PAGE_SIZE_BYTES;
    if (addr < DFLASH_BASE) return -1;    /* 禁止擦 boot */

    return prv_ErasePages(addr, 1u);
}

int Bsp_Flash_WriteDflash_Addr(uint32_t addr, const uint8_t *data, size_t len)
{
    if (data == NULL) return -1;
    if (!prv_InRange(addr, len, DFLASH_BASE, DFLASH_END)) return -1;

    return prv_Program(addr, data, len);
}