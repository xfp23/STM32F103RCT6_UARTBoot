#include "Middleware.h"

void Middleware_Init(void)
{
	MicroMem_Init();

    MgrModbusSlave_Init();
}

void Middleware_TickHandler(void)
{
    MgrModbusSlave_TickHandler();
}

void Middleware_TimerHandler(void)
{
    MgrModbusSlave_TimerHandler();
}
