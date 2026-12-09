#include "UserApp.h"

//#define BOOT_FLAG_ADDR    0x08008000U

//__attribute__((at(BOOT_FLAG_ADDR)))
const uint8_t boot_data[4] = {
    0x00, 0x02, 0xAA, 0x55
};

uint8_t data_read[4] = {0};

void UserApp_Init(void)
{
    Bsp_Flash_WriteDflash(0,boot_data,sizeof(boot_data));
    Bsp_Flash_ReadDflash(0,data_read,sizeof(boot_data));
}
