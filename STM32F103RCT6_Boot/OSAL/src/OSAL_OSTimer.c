#include "OSAL_OSTimer.h"
#include "main.h"

void OSAL_OSTimer_SysTick(void *args)
{
    (void)args;
    Middleware_TickHandler();
}
