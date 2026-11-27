#ifndef __BSP_H
#define  __BSP_H

#include "stm32f4xx.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TIM2_PERIOD_TICKS 16000

bool usart_buffer_read(uint8_t* c);
void assert_failed(const char* , int);
void setup_usart2(void);
void usart_write(USART_TypeDef *usart, char c);
void send_char(char c);
void send_string(const char *s);
int __io_putchar(int ch);
void setup_tim2(void);
void setup_i2c1(void);
extern volatile uint32_t usart_buffer_lost_count;
extern volatile bool tick_100ms;
uint8_t i2c_read_register(uint8_t device_address, uint8_t register_address);
void i2c_write_register(uint8_t device_address, uint8_t register_address, uint8_t value);

#ifdef __cplusplus
}
#endif

#endif
