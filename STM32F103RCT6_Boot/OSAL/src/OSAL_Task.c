#include "main.h"
#include "OSAL_Task.h"
#include "UserApp.h"

void OSAL_TASK_SysRelay(void *param)
{
	(void)param;
	Bsp_TimerHandler();
	Middleware_TimerHandler();
}

void OSAL_Task_Life(void *param)
{
	(void)param;
	HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_10);
//	HAL_UART_Transmit_DMA(&huart1,(const uint8_t*)"Merry Christmas",15);
}
