#ifndef __BSP_H
#define  __BSP_H

#include "stm32f4xx.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PWM_PERIOD_TICKS 0x3E80

bool usart_buffer_read(uint8_t* c);
void assert_failed(const char* , int);
void setup_usart2(void);
void usart_write(USART_TypeDef *usart, char c);
void send_char(char c);
void send_string(const char *s);
int __io_putchar(int ch);
void setup_pwm(void);
extern volatile uint32_t usart_buffer_lost_count;
extern volatile bool read_adc_value;
void setup_adc(void);
uint16_t adc_read(void);

#ifdef __cplusplus
}
#endif

#endif
