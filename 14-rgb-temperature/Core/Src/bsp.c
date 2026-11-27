#include "bsp.h"
#include <stdbool.h>
#define USART_BUFFER_SIZE 32
#define USART_BUFFER_MASK (USART_BUFFER_SIZE - 1)
#define MPU6050_SLEEP_MASK 0x40

void assert_failed(const char* handler_name, int code_line) {
	while(1) {

	}
}

static uint8_t usart_buffer[USART_BUFFER_SIZE];

volatile uint32_t usart_buffer_lost_count = 0;

static volatile size_t usart_buffer_index_read = 0;
static volatile size_t usart_buffer_index_write = 0;
volatile uint32_t clock_counter = 0;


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

void setup_led() {
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
	GPIOA->MODER &= ~GPIO_MODER_MODER5_Msk;
	GPIOA->MODER |= GPIO_MODER_MODER5_0; // Set PA5 as output
}

void setup_rgb() {
	RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
	GPIOB->MODER &= ~GPIO_MODER_MODER1_Msk & ~GPIO_MODER_MODER4_Msk & ~GPIO_MODER_MODER5_Msk;
	GPIOB->MODER |= GPIO_MODER_MODER1_1 | GPIO_MODER_MODER4_1 | GPIO_MODER_MODER5_1;
	GPIOB->AFR[0] &= ~GPIO_AFRL_AFSEL1_Msk & ~GPIO_AFRL_AFSEL4_Msk & ~GPIO_AFRL_AFSEL5_Msk;
	GPIOB->AFR[0] |= GPIO_AFRL_AFSEL1_1 | GPIO_AFRL_AFSEL4_1 | GPIO_AFRL_AFSEL5_1;
	GPIOB->PUPDR &= ~GPIO_PUPDR_PUPD4_Msk;
	TIM3->PSC = 61;
	TIM3->ARR = 255;
	TIM3->CCMR1 |= TIM_CCMR1_OC1PE | TIM_CCMR1_OC2PE;
	TIM3->CCMR1 &= ~TIM_CCMR1_OC1M_Msk & ~TIM_CCMR1_OC2M_Msk;
	TIM3->CCMR1 |= TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC2M_2 | TIM_CCMR1_OC2M_1;
	TIM3->CCMR2 |= TIM_CCMR2_OC4PE;
	TIM3->CCMR2 &= ~TIM_CCMR2_OC4M_Msk;
	TIM3->CCMR2 |= TIM_CCMR2_OC4M_2 | TIM_CCMR2_OC4M_1;

	TIM3->CCR1 = 128;
	TIM3->CCR2 = 128;
	TIM3->CCR4 = 128;

	TIM3->CCER |= TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC4E;
	TIM3->EGR = TIM_EGR_UG;
	TIM3->CR1 |= TIM_CR1_CEN;
}

void set_rgb_color(uint8_t r, uint8_t g, uint8_t b) {
	TIM3->CCR1 = r;
	TIM3->CCR2 = g;
	TIM3->CCR4 = b;
}

void led_on() {
	GPIOA->BSRR = GPIO_BSRR_BS5;
}

void led_off() {
	GPIOA->BSRR = GPIO_BSRR_BR5;
}

void led_xor() {
	if (GPIOA->ODR & GPIO_ODR_OD5) {
		led_off();
	} else {
		led_on();
	}
}

static bool wait_for_flag(uint32_t mask) {
	uint32_t start_time = clock_counter;
	while ((I2C1->SR1 & mask) == 0) {
		if (clock_counter - start_time >= 2) {
			return false;
		}
	}
	return true;
}

static bool wait_for_stop() {
	uint32_t start_time = clock_counter;
	while ((I2C1->CR1 & I2C_CR1_STOP) != 0) {
		if (clock_counter - start_time >= 2) {
			return false;
		}
	}
	return true;
}

static void reset_i2c(void) {
	I2C1->CR1 |= I2C_CR1_STOP; // Generate stop condition
	setup_i2c1();
}

bool i2c_read_register(uint8_t* result, uint8_t device_address, uint8_t register_address) {
	if(!wait_for_stop()) {
		reset_i2c();
		return false;
	}

	I2C1->CR1 |= I2C_CR1_START; // Generate start condition
	if (!wait_for_flag(I2C_SR1_SB)) {
		reset_i2c();
		return false;
	}

	I2C1->DR = (device_address << 1) | 0; // Send device address with write bit
	if (!wait_for_flag(I2C_SR1_ADDR)) {
		reset_i2c();
		return false;
	}
	(void)I2C1->SR2;

	I2C1->DR = register_address; // Send register address
	if (!wait_for_flag(I2C_SR1_BTF)) {
		reset_i2c();
		return false;
	}

	I2C1->CR1 |= I2C_CR1_START; // Generate start 2 condition
	if (!wait_for_flag(I2C_SR1_SB)) {
		reset_i2c();
		return false;
	}

	I2C1->DR = (device_address << 1) | 1; // Send device address with read bit
	if (!wait_for_flag(I2C_SR1_ADDR)) {
		reset_i2c();
		return false;
	}
	I2C1->CR1 &= ~I2C_CR1_ACK; // Disable ACK for the last byte
	(void)I2C1->SR2;
	I2C1->CR1 |= I2C_CR1_STOP; // Generate stop condition

	if (!wait_for_flag(I2C_SR1_RXNE)) {
		reset_i2c();
		return false;
	}
	*result = (uint8_t)I2C1->DR; // Read data from the register
	return true; // Return success
}

bool i2c_write_register(uint8_t device_address, uint8_t register_address, uint8_t value) {
	if(!wait_for_stop()) {
		reset_i2c();
		return false;
	}

	I2C1->CR1 |= I2C_CR1_START; // Generate start condition
	if(!wait_for_flag(I2C_SR1_SB)) {
		reset_i2c();
		return false;
	}

	I2C1->DR = (device_address << 1) | 0; // Send device address with write bit
	if(!wait_for_flag(I2C_SR1_ADDR)) {
		reset_i2c();
		return false;
	}
	(void)I2C1->SR2;

	I2C1->DR = register_address;
	if(!wait_for_flag(I2C_SR1_TXE)) {
		reset_i2c();
		return false;
	}

	I2C1->DR = value;
	if(!wait_for_flag(I2C_SR1_BTF)) {
		reset_i2c();
		return false;
	}

	I2C1->CR1 |= I2C_CR1_STOP; // Generate stop condition
	return true; 
}

void wakeup_sensor() {
	i2c_write_register(MPU6050_ADDRESS, 0x6B, 0x00); // Wake up MPU6050 by writing 0 to PWR_MGMT_1 register
}

void sleep_sensor() {
	i2c_write_register(MPU6050_ADDRESS, 0x6B, 0x40); // Sleep MPU6050 by writing 1 to PWR_MGMT_1 register
}

bool is_sensor_sleeping() {
	uint8_t result = 0;
	if (i2c_read_register(&result, MPU6050_ADDRESS, 0x6B)) {
		if ((result & MPU6050_SLEEP_MASK) != 0) {
			return true;
		} else {
			return false;
		}
	} else {
		wakeup_sensor();
		return true;
	}
}
 
void TIM2_IRQHandler(void) {
	TIM2->SR = ~TIM_SR_UIF;
	clock_counter++; // Increment the clock counter every 1 ms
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
