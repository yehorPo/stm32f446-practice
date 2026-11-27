#ifndef __BSP_H
#define  __BSP_H

#include "stm32f4xx.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TIM2_PERIOD_TICKS 16000
#define MPU6050_ADDRESS 0x68


extern volatile uint32_t usart_buffer_lost_count;
extern volatile uint32_t clock_counter;



void setup_usart2(void);
void setup_rgb(void);
void setup_led(void);
void setup_tim2(void);
void setup_i2c1(void);
void usart_write(USART_TypeDef *usart, char c);
void send_char(char c);
void send_string(const char *s);
int __io_putchar(int ch);
void wakeup_sensor(void);
void sleep_sensor(void);
bool is_sensor_sleeping(void);
bool i2c_write_register(uint8_t device_address, uint8_t register_address, uint8_t value);
bool i2c_read_register(uint8_t* result, uint8_t device_address, uint8_t register_address);
bool usart_buffer_read(uint8_t* c);
void set_rgb_color(uint8_t r, uint8_t g, uint8_t b);
void assert_failed(const char* , int);
void led_on(void);
void led_off(void);
void led_xor(void);

#ifdef __cplusplus
}
#endif

#endif
