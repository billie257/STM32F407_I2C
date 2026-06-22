#ifndef __BOARD_H__
#define __BOARD_H__

#include "driver_usart.h"

void board_lowlevel_init(void);

extern usart_desc_t usart_1;

#endif /* __BOARD_H__ */
