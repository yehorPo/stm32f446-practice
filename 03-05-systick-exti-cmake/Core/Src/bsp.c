#include "bsp.h"
#include "stm32f4xx.h"

void assert_failed(const char* handler_name, int code_line) {
	while(1) {

	}
}

void SysTick_Handler(void) {
	GPIOA->ODR ^=  GPIO_ODR_OD5;
}

void EXTI15_10_IRQHandler(void) {
	if (GPIOA->ODR & GPIO_ODR_OD5) {
		GPIOA->BSRR = GPIO_BSRR_BR5;
	} else {
		GPIOA->BSRR = GPIO_BSRR_BS5;	
	}
	EXTI->PR = EXTI_PR_PR13;
}
