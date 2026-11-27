#ifndef __BSP_H
#define  __BSP_H

#include "stm32f4xx.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif
bool usart_buffer_read(uint8_t* c);
void assert_failed(const char* , int);
void SysTick_Handler(void);
void EXTI15_10_IRQHandler(void);
void setup_usart2(void);
void setup_usart1(void);
void usart_write(USART_TypeDef *usart, char c);
uint32_t usart_read(USART_TypeDef *usart);
void send_char(char c);
void init_board(void);
void led_on(void);
void led_off(void);
void init_systick(void);
void send_string(const char *s);
int __io_putchar(int ch);
extern volatile int tick_enabled;
extern volatile uint32_t usart_buffer_lost_count;

#ifdef __cplusplus
}
#endif

#endif
