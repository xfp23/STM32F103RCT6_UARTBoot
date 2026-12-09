#ifndef BSP_FLASH_H
#define BSP_FLASH_H

#include <stdint.h>
#include <stddef.h>
#include "stm32f1xx_hal.h"

#ifdef __cplusplus
extern "C"
{
#endif

/* ============================================================================
 *  STM32F103RCT6 : 256KB Flash, 页大小 2KB, 半字编程
 * ==========================================================================*/
#define FLASH_BASE_ADDR             (0x08000000u)
#define FLASH_TOTAL_SIZE            (256u * 1024u)
#define FLASH_END_ADDR              (FLASH_BASE_ADDR + FLASH_TOTAL_SIZE)   /* 0x08040000 */
#define FLASH_PAGE_SIZE_BYTES       (2u * 1024u)
#define FLASH_PAGE_COUNT            (FLASH_TOTAL_SIZE / FLASH_PAGE_SIZE_BYTES) /* 128 */

/* ---- Bootloader 区: 32KB ---- */
#define BOOTLOADER_FLASH_START      (FLASH_BASE_ADDR)
#define BOOTLOADER_FLASH_SIZE       (32u * 1024u)
#define BOOTLOADER_FLASH_END        (BOOTLOADER_FLASH_START + BOOTLOADER_FLASH_SIZE) /* 0x08008000 */

/* ---- 模拟 Dflash 区: boot 之后 3 页 = 6KB ---- */
#define DFLASH_SECTOR_SIZE          (FLASH_PAGE_SIZE_BYTES)
#define DFLASH_SECTOR_CNT           (3u)
#define DFLASH_BASE                 (BOOTLOADER_FLASH_END)                           /* 0x08008000 */
#define DFLASH_END                  (DFLASH_BASE + DFLASH_SECTOR_CNT * DFLASH_SECTOR_SIZE) /* 0x08009800 */

/* ---- APP 区: Dflash 之后到 Flash 末尾 ---- */
#define APP_FLASH_START             (DFLASH_END)                                     /* 0x08009800 */
#define APP_FLASH_END               (FLASH_END_ADDR)

/* 兼容旧命名 */
#define PFLASH_BLOCK0_BASE          (FLASH_BASE_ADDR)
#define PFLASH_END                  (FLASH_END_ADDR)

/**
 * @brief 初始化flash
 */
extern void Bsp_Flash_Init(void);

/**
 * @brief 读取Dflash(按扇区)
 * @param sector 扇区号 (0 ~ DFLASH_SECTOR_CNT-1)
 * @param buf    目标缓冲区
 * @param len    字节长度 (<= DFLASH_SECTOR_SIZE)
 * @return 0 成功 -1 失败
 */
extern int Bsp_Flash_ReadDflash(uint8_t sector, uint8_t *buf, size_t len);

/**
 * @brief 写Dflash(按扇区), 会先擦除整个扇区再写入, 剩余部分保持0xFF
 * @param sector 扇区号 (0 ~ DFLASH_SECTOR_CNT-1)
 * @param data   数据
 * @param len    字节长度 (<= DFLASH_SECTOR_SIZE)
 * @return 0 成功 -1 失败
 */
extern int Bsp_Flash_WriteDflash(uint8_t sector, const uint8_t *data, size_t len);

/**
 * @brief 读pflash (只允许 Dflash/APP 区域, 也就是 boot 之后)
 */
extern int Bsp_Flash_ReadPflash(uint32_t addr, uint8_t *buf, size_t len);

/**
 * @brief 写pflash (仅允许 APP 区, 目标必须已擦除, 地址需2字节对齐, 奇数长度尾部补0xFF)
 */
extern int Bsp_Flash_WritePflash(uint32_t addr, const uint8_t *data, size_t len);

/**
 * @brief 整块擦除: 本芯片仅 block0, 且只擦除 APP 区 (不会擦 boot 和 Dflash)
 * @param block 0
 */
extern int Bsp_Flash_EraseBlock(uint8_t block);

/**
 * @brief 按地址擦除 (地址需页对齐, len向上取整到页; 范围限 Dflash+APP)
 */
extern int Bsp_Flash_Erase(uint32_t addr, size_t len);

/**
 * @brief 擦除指定页
 * @param block 0
 * @param sect  页号 (相对Flash起始, 0 ~ 127), boot占用的页会被拒绝
 */
extern int Bsp_Flash_EraseSect(uint8_t block, uint32_t sect);

/**
 * @brief 按绝对地址写Dflash (不擦除, 目标必须已擦除)
 */
extern int Bsp_Flash_WriteDflash_Addr(uint32_t addr, const uint8_t *data, size_t len);

/**
 * @brief 擦除整个APP区
 */
extern int Bsp_Flash_EraseApp(void);

#ifdef __cplusplus
}
#endif

#endif