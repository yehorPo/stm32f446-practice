#include "bsp.h"
#define USART_BUFFER_SIZE 32
#define USART_BUFFER_MASK (USART_BUFFER_SIZE - 1)

void assert_failed(const char* handler_name, int code_line) {
	while(1) {

	}
}

volatile int tick = 0;

volatile int tick_enabled;

static uint8_t usart_buffer[USART_BUFFER_SIZE];

volatile uint32_t usart_buffer_lost_count = 0;

static volatile size_t usart_buffer_index_read = 0;
static volatile size_t usart_buffer_index_write = 0;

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

void SysTick_Handler(void) {
	if (tick + 1 < 16) {
		tick++;
	} else {
		tick = 0;
		tick_enabled = 1;
	}
}

void EXTI15_10_IRQHandler(void) {
	if (GPIOA->ODR & GPIO_ODR_OD5) {
		GPIOA->BSRR = GPIO_BSRR_BR5;
	} else {
		GPIOA->BSRR = GPIO_BSRR_BS5;	
	}
	EXTI->PR = EXTI_PR_PR13;
}

void USART2_IRQHandler(void) {
	if (USART2->SR & USART_SR_RXNE) {
		usart_buffer_write(USART2->DR);
	}
	// usart_read(USART2);
	// if (GPIOA->ODR & GPIO_ODR_OD5) {
	// 	GPIOA->BSRR = GPIO_BSRR_BR5;
	// } else {
	// 	GPIOA->BSRR = GPIO_BSRR_BS5;	
	// }
}

void led_on(void){
	GPIOA->ODR |= GPIO_ODR_OD5;
}

void led_off(void){
	GPIOA->ODR &= ~GPIO_ODR_OD5;	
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

void setup_usart1(void) {
	RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
	GPIOA->MODER &= ~GPIO_MODER_MODER9_Msk;
	GPIOA->MODER |= GPIO_MODER_MODER9_1;
	GPIOA->AFR[1] &= ~GPIO_AFRH_AFSEL9_Msk;
	GPIOA->AFR[1] |= (7 << GPIO_AFRH_AFSEL9_Pos);
	USART1->BRR = 0x8b; // APB2 теж 16 MHz після reset → той самий BRR
	USART1->CR1 = USART_CR1_UE | USART_CR1_TE;
}

void usart_write(USART_TypeDef *usart, char c) {
	while((usart->SR & USART_SR_TXE) == 0);
	usart->DR = c;
}

uint32_t usart_read(USART_TypeDef *usart) {
	while((usart->SR & USART_SR_RXNE) == 0);
	return usart->DR;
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

void init_board(void) {
	RCC->AHB1ENR |= (RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOCEN);
    GPIOA->MODER &= ~GPIO_MODER_MODER5_Msk;
    GPIOC->MODER &= ~GPIO_MODER_MODER13_Msk;
    GPIOA->MODER |=  GPIO_MODER_MODER5_0; 
}

void init_systick(void) {
	SysTick->VAL = 0;
    SysTick->LOAD = SystemCoreClock / 16 - 1;
    SysTick->CTRL = SysTick_CTRL_ENABLE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_CLKSOURCE_Msk;
}

int __io_putchar(int ch) {
	send_char(ch);
	return ch;
}