#include "bsp.h"
#define USART_BUFFER_SIZE 32
#define USART_BUFFER_MASK (USART_BUFFER_SIZE - 1)
#define PWM_PERIOD_TICKS 0x3E80
#define PWM_CYCLE_TICKS 0xf

void assert_failed(const char* handler_name, int code_line) {
	while(1) {

	}
}

static uint8_t usart_buffer[USART_BUFFER_SIZE];

volatile uint32_t usart_buffer_lost_count = 0;

static volatile size_t usart_buffer_index_read = 0;
static volatile size_t usart_buffer_index_write = 0;
static int32_t delta = PWM_CYCLE_TICKS; 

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

void TIM2_IRQHandler(void) {
	TIM2->SR = ~TIM_SR_UIF;
	int32_t temp = (int32_t)TIM2->CCR1 + delta;
	if (temp >= PWM_PERIOD_TICKS) {
		delta = -PWM_CYCLE_TICKS;
		temp = PWM_PERIOD_TICKS;
	} else if (temp <= 0) {
		delta = PWM_CYCLE_TICKS;
		temp = 0;
	}
	TIM2->CCR1 = temp;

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
