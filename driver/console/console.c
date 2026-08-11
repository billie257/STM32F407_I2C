#include <string.h>
#include "stm32f4xx.h"
#include "console.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

static SemaphoreHandle_t uart_tx_done_semphr;
static SemaphoreHandle_t uart_tx_busy_mux;
static console_received_func_t received_func;

static void console_io_init(void)
{
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource9, GPIO_AF_USART1);
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource10, GPIO_AF_USART1);

	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_StructInit(&GPIO_InitStructure);
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_High_Speed;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9 | GPIO_Pin_10;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
}

static void console_usart_init(void)
{
	USART_InitTypeDef USART_InitStructure;
	USART_StructInit(&USART_InitStructure);
	USART_InitStructure.USART_BaudRate = 115200u;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;		
		
	USART_Init(USART1, &USART_InitStructure);   
	USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
	USART_DMACmd(USART1, USART_DMAReq_Tx, ENABLE);
	USART_Cmd(USART1, ENABLE);
}

static void console_dma_init(void)
{
	DMA_InitTypeDef DMA_InitStruct;
	DMA_StructInit(&DMA_InitStruct);
	DMA_InitStruct.DMA_Channel = DMA_Channel_4;
	DMA_InitStruct.DMA_PeripheralBaseAddr = (uint32_t)&USART1->DR;
	DMA_InitStruct.DMA_DIR = DMA_DIR_MemoryToPeripheral;
	DMA_InitStruct.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
	DMA_InitStruct.DMA_MemoryInc = DMA_MemoryInc_Enable;
	DMA_InitStruct.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
	DMA_InitStruct.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
	DMA_InitStruct.DMA_Mode = DMA_Mode_Normal;
	DMA_InitStruct.DMA_Priority = DMA_Priority_Low;
	DMA_InitStruct.DMA_FIFOMode = DMA_FIFOMode_Enable;
	DMA_InitStruct.DMA_FIFOThreshold = DMA_FIFOThreshold_Full;
	DMA_InitStruct.DMA_MemoryBurst = DMA_MemoryBurst_INC8;
	DMA_InitStruct.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;
	DMA_Init(DMA2_Stream7, &DMA_InitStruct);
	DMA_ITConfig(DMA2_Stream7, DMA_IT_TC, ENABLE);
}

static void console_int_init(void)
{
	NVIC_InitTypeDef NVIC_InitStruct;
	NVIC_InitStruct.NVIC_IRQChannel = USART1_IRQn;
	NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 5;
	NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStruct);
	NVIC_SetPriority(USART1_IRQn, 5);

	NVIC_InitStruct.NVIC_IRQChannel = DMA2_Stream7_IRQn;
	NVIC_Init(&NVIC_InitStruct);
	NVIC_SetPriority(DMA2_Stream7_IRQn, 5);
}


void console_init(void)
{
	uart_tx_done_semphr = xSemaphoreCreateBinary();
	configASSERT(uart_tx_done_semphr);

	uart_tx_busy_mux = xSemaphoreCreateMutex();
	configASSERT(uart_tx_busy_mux);

	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);

	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

	console_usart_init();
	console_dma_init();
	console_int_init();
	console_io_init();
}

void console_write(const char str[])
{
	int len = strlen(str);
    do
	{
		xSemaphoreTake(uart_tx_busy_mux, portMAX_DELAY); // 上锁

		uint32_t chunk_size = len < 65535 ? len : 65535;
		DMA2_Stream7->M0AR = (uint32_t)str;
		DMA2_Stream7->NDTR = chunk_size;
		DMA_Cmd(DMA2_Stream7, ENABLE);

		xSemaphoreTake(uart_tx_done_semphr, portMAX_DELAY); // 阻塞等待

		while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET); // 在解锁前，等最后一个字节物理发送完毕
		USART_ClearFlag(USART1, USART_FLAG_TC);

		xSemaphoreGive(uart_tx_busy_mux); // 解锁

		str += chunk_size;
		len -= chunk_size;
	} while (len > 0);
	

}

void console_received_callback_register(console_received_func_t func)
{
	received_func = func;
}

void USART1_IRQHandler(void)
{
	if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
	{
		if (received_func != NULL)
		{
			uint8_t data = USART_ReceiveData(USART1);
		    received_func(data);
		}
		 
		USART_ClearITPendingBit(USART1, USART_IT_RXNE);
	}		
}

void DMA2_Stream7_IRQHandler(void)
{
	if (DMA_GetITStatus(DMA2_Stream7, DMA_IT_TCIF7) == SET)
	{
		BaseType_t pxHigherPriorityTaskWoken;
		xSemaphoreGiveFromISR(uart_tx_done_semphr, &pxHigherPriorityTaskWoken); // DMA完成->通知
		portYIELD_FROM_ISR(pxHigherPriorityTaskWoken);

		DMA_ClearITPendingBit(DMA2_Stream7, DMA_IT_TCIF7);
	}
}
