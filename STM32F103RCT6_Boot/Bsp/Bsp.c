#include "Bsp.h"

void Bsp_Init(void)
{
    Bsp_Flash_Init();
    
#if BSP_UART_ENABLE
    Bsp_Uart_Init();
#endif
}

void Bsp_TimerHandler(void)
{
#if BSP_WDG_ENABLE
    Bsp_Wdg_Feed();
#endif
}