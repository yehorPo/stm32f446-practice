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
volatile bool read_adc_value = false;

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

void setup_pwm(void) {
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
	RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
	GPIOA->MODER &= ~GPIO_MODER_MODER5_Msk;
	GPIOA->MODER |= GPIO_MODER_MODER5_1;
	GPIOA->AFR[0] &= ~GPIO_AFRL_AFSEL5_Msk;
	GPIOA->AFR[0] |= (1 << GPIO_AFRL_AFSEL5_Pos);
	TIM2->CCMR1 |= TIM_CCMR1_OC1PE;
	TIM2->CCMR1 &= ~TIM_CCMR1_OC1M_Msk;
	TIM2->CCMR1 |= (6 << TIM_CCMR1_OC1M_Pos);
	TIM2->PSC = 0;
	TIM2->ARR = PWM_PERIOD_TICKS - 1;
	TIM2->CCR1 = PWM_PERIOD_TICKS / 4;
	TIM2->CCER |= TIM_CCER_CC1E;
	TIM2->EGR = TIM_EGR_UG;
	TIM2->SR = ~TIM_SR_UIF;
	TIM2->DIER |= TIM_DIER_UIE;
	NVIC_EnableIRQ(TIM2_IRQn);
	TIM2->CR1 |= TIM_CR1_CEN;
}

void setup_adc(void) {
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
	RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
	GPIOA->MODER |= GPIO_MODER_MODER0_Msk;
	ADC123_COMMON->CCR &= ~ADC_CCR_ADCPRE_Msk; // Set ADC prescaler to 2 -> 8 MHz
	// ADC1->SMPR2 &= ~ADC_SMPR2_SMP0_Msk; // Set sample time to 3 cycles
	// ADC1->SMPR2 |= (7 << ADC_SMPR2_SMP0_Pos); // Set sample time to to 480 cycles for better accuracy
	ADC1->SQR1 &= ~ADC_SQR1_L_Msk; // Set regular sequence length to 1
	ADC1->SQR3 &= ~ADC_SQR3_SQ1_Msk; // Set to channel 0
	ADC1->CR2 &= ~ADC_CR2_CONT; // Enable single conversion mode
	ADC1->CR2 |= ADC_CR2_ADON;  // Enable ADC. tSTAB 2-3 us (datasheet); first SWSTART comes ~100 ms later from TIM2 flag, so no delay needed
}

uint16_t adc_read(void) {
	ADC1->CR2 |= ADC_CR2_SWSTART;
	while((ADC1->SR & ADC_SR_EOC) == 0); // Wait for conversion to complete
	return (uint16_t)ADC1->DR; // Return the converted value
}

void TIM2_IRQHandler(void) {
	TIM2->SR = ~TIM_SR_UIF;
	if (clock_counter >= 99) { // 100 ms
		clock_counter = 0;
		read_adc_value = true;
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
