#include <stdio.h>
#include "stm32f4xx.h"
#include "usart_desc.h"
#include "driver_usart.h"

void board_lowlevel_init(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
}

// ####################  usart define  #################### 
static struct usart_desc usart1_desc = {USART1,GPIO_Pin_9 | GPIO_Pin_10, 115200u, 
																USART_StopBits_1, GPIO_PinSource9, 
																GPIO_PinSource10, GPIO_AF_USART1};

usart_desc_t usart_1 = &usart1_desc;
																
void USART1_IRQHandler(void)
{
		if (USART_GetITStatus(usart_1->USARTx, USART_IT_RXNE) != RESET)
		{
			 if (usart_1->func != NULL)
			 {
					uint8_t data = USART_ReceiveData(usart_1->USARTx);
				  usart_1->func(data);
			 }
			 
			 USART_ClearITPendingBit(usart_1->USARTx, USART_IT_RXNE);
		}		
}

