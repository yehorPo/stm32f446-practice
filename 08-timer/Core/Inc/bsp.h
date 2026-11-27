#ifndef __BSP_H
#define  __BSP_H

#include "stm32f4xx.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif
bool usart_buffer_read(uint8_t* c);
void assert_failed(const char* , int);
void setup_usart2(void);
void usart_write(USART_TypeDef *usart, char c);
void send_char(char c);
void init_board(void);
void send_string(const char *s);
int __io_putchar(int ch);
void init_tim2(void);
extern volatile uint32_t usart_buffer_lost_count;

#ifdef __cplusplus
}
#endif

#endif
