#include "bsp.h"
#include <stdbool.h>
#define USART_BUFFER_SIZE 32
#define USART_BUFFER_MASK (USART_BUFFER_SIZE - 1)

void assert_failed(const char* handler_name, int code_line) {
	while(1) {

	}
}

static uint8_t usart_buffer[USART_BUFFER_SIZE];

volatile uint32_t usart_buffer_lost_count = 0;

static volatile size_t usart_buffer_index_read = 0;
static volatile size_t usart_buffer_index_write = 0;
static size_t clock_counter = 0;
volatile bool tick_100ms = false;

static void usart_buffer_write(uint8_t c) {
	size_t next_index = ((usart_buffer_index_write + 1) & USART_BUFFER_MASK);
	if (next_index == usart_buffer_index_read) {
		usart_buffer_lost_count++;
		return;
	} else {
		usart_buffer[usart_buffer_index_write] = c;
		usart_buffer_index_write = next_index;
	}
}

bool usart_buffer_read(uint8_t* c) {
	if (usart_buffer_index_read == usart_buffer_index_write) {
		return false;
	} else {
		*c = usart_buffer[usart_buffer_index_read];
		usart_buffer_index_read = ((usart_buffer_index_read + 1) & USART_BUFFER_MASK);
		return true;
	}
}

void USART2_IRQHandler(void) {
	if (USART2->SR & USART_SR_RXNE) {
		usart_buffer_write(USART2->DR);
	}
}

void setup_usart2(void) {
	RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
	GPIOA->MODER &= ~(GPIO_MODER_MODER2_Msk | GPIO_MODER_MODER3_Msk);
	GPIOA->MODER |= (GPIO_MODER_MODER2_1 | GPIO_MODER_MODER3_1);
	GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL2_Msk | GPIO_AFRL_AFSEL3_Msk);
	GPIOA->AFR[0] |= (7 << GPIO_AFRL_AFSEL2_Pos) | (7 << GPIO_AFRL_AFSEL3_Pos);
	USART2->BRR = 0x8b; // 115200 baud rate)
	USART2->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
	USART2->CR1 |= USART_CR1_RXNEIE; // Enable RX interrupt
	NVIC_EnableIRQ(USART2_IRQn);
}

void setup_tim2(void) {
	RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
	TIM2->PSC = 0;
	TIM2->ARR = TIM2_PERIOD_TICKS - 1; // 16 000 ticks at 16 MHz = 1 ms
	TIM2->EGR = TIM_EGR_UG;
	TIM2->SR = ~TIM_SR_UIF;
	TIM2->DIER |= TIM_DIER_UIE;
	NVIC_EnableIRQ(TIM2_IRQn);
	TIM2->CR1 |= TIM_CR1_CEN;
}

void setup_i2c1(void) {
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
	GPIOB->OTYPER |= (GPIO_OTYPER_OT8 | GPIO_OTYPER_OT9);
	GPIOB->AFR[1] &= ~(GPIO_AFRH_AFSEL8_Msk | GPIO_AFRH_AFSEL9_Msk);
	GPIOB->AFR[1] |= (4 << GPIO_AFRH_AFSEL8_Pos) | (4 << GPIO_AFRH_AFSEL9_Pos);
	GPIOB->MODER &= ~(GPIO_MODER_MODER8_Msk | GPIO_MODER_MODER9_Msk);
	GPIOB->MODER |= (GPIO_MODER_MODER8_1 | GPIO_MODER_MODER9_1);
	RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;
	I2C1->CR1 |= I2C_CR1_SWRST; // Reset I2C1
	I2C1->CR1 &= ~I2C_CR1_SWRST; // Release reset
	I2C1->CR2 &= ~I2C_CR2_FREQ_Msk;
	I2C1->CR2 |= (16 << I2C_CR2_FREQ_Pos); // Set peripheral clock frequency to 16 MHz
	I2C1->CCR &= ~I2C_CCR_CCR_Msk;
	I2C1->CCR |= (80 << I2C_CCR_CCR_Pos); // Set clock control register for 100 kHz
	I2C1->TRISE &= ~I2C_TRISE_TRISE_Msk;
	I2C1->TRISE |= (17 << I2C_TRISE_TRISE_Pos); // Set maximum rise time for 100 kHz
	I2C1->CR1 |= I2C_CR1_PE; // Enable I2C1
}

uint8_t i2c_read_register(uint8_t device_address, uint8_t register_address) {
	I2C1->CR1 |= I2C_CR1_START; // Generate start condition
	while((I2C1->SR1 & I2C_SR1_SB) == 0);
	
	I2C1->DR = (device_address << 1) | 0; // Send device address with write bit
	while((I2C1->SR1 & I2C_SR1_ADDR) == 0);
	(void)I2C1->SR2;

	I2C1->DR = register_address; // Send register address
	while((I2C1->SR1 & I2C_SR1_BTF) == 0);

	I2C1->CR1 |= I2C_CR1_START; // Generate start 2 condition
	while((I2C1->SR1 & I2C_SR1_SB) == 0);

	I2C1->DR = (device_address << 1) | 1; // Send device address with read bit
	while((I2C1->SR1 & I2C_SR1_ADDR) == 0);
	I2C1->CR1 &= ~I2C_CR1_ACK; // Disable ACK for the last byte
	(void)I2C1->SR2;
	I2C1->CR1 |= I2C_CR1_STOP; // Generate stop condition

	while((I2C1->SR1 & I2C_SR1_RXNE) == 0);
	return (uint8_t)I2C1->DR; // Read data from the register
}

void i2c_write_register(uint8_t device_address, uint8_t register_address, uint8_t value) {
	I2C1->CR1 |= I2C_CR1_START; // Generate start condition
	while((I2C1->SR1 & I2C_SR1_SB) == 0);

	I2C1->DR = (device_address << 1) | 0; // Send device address with write bit
	while((I2C1->SR1 & I2C_SR1_ADDR) == 0);
	(void)I2C1->SR2;

	I2C1->DR = register_address;
	while((I2C1->SR1 & I2C_SR1_TXE) == 0);

	I2C1->DR = value;
	while((I2C1->SR1 & I2C_SR1_BTF) == 0);

	I2C1->CR1 |= I2C_CR1_STOP; // Generate stop condition
}

void TIM2_IRQHandler(void) {
	TIM2->SR = ~TIM_SR_UIF;
	if (clock_counter >= 99) { // 100 ms
		clock_counter = 0;
		tick_100ms = true;
	} else {
		clock_counter++;
	}
}

void usart_write(USART_TypeDef *usart, char c) {
	while((usart->SR & USART_SR_TXE) == 0);
	usart->DR = c;
}

void send_char(char c) {
	usart_write(USART2, c);
}

void send_string(const char *s) {
	while(*s) {
		send_char(*s);
		s++;
	}
}

int __io_putchar(int ch) {
	send_char(ch);
	return ch;
}
