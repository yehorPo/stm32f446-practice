#ifndef __BSP_H
#define  __BSP_H

#include "stm32f4xx.h"

#ifdef __cplusplus
extern "C" {
#endif

void assert_failed(const char* , int);
void SysTick_Handler(void);
void EXTI15_10_IRQHandler(void);
void setup_usart2(void);
void setup_usart1(void);
void usart_write(USART_TypeDef *usart, char c);
void send_char(char c);
void init_board(void);
void init_systick(void);
void send_string(const char *s);
int __io_putchar(int ch);
extern volatile int tick_enabled;

#ifdef __cplusplus
}
#endif

#endif
