#ifndef __DRIVER_USART_H__
#define __DRIVER_USART_H__

#include <stdint.h>

typedef void (*usart_received_func_t)(uint8_t data);

void usart_init(void);
void usart_write(const char str[]);
void usart_received_callback_register(usart_received_func_t func);

#endif /* __DRIVER_USART_H__ */
