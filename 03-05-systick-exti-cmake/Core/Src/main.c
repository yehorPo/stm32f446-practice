#include "stm32f4xx.h"

void blinker(void) {
	for(;;) {
		for (volatile int i = 0; i < 400000; i++) { }

		GPIOA->ODR |= GPIO_ODR_OD5;

		for (volatile int i = 0; i < 400000; i++) { }

		GPIOA->ODR &= ~GPIO_ODR_OD5;
	}
}

int main(void)
{
    RCC->AHB1ENR |= (RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOCEN);
    GPIOA->MODER &= ~GPIO_MODER_MODER5_Msk;      // очистити поле PA5
    GPIOC->MODER &= ~GPIO_MODER_MODER13_Msk;
    GPIOA->MODER |=  GPIO_MODER_MODER5_0;      // PA5 = вихід (01)


//    SysTick->VAL = 0;
//    SysTick->LOAD = SystemCoreClock/2 - 1;
//    SysTick->CTRL = SysTick_CTRL_ENABLE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_CLKSOURCE_Msk;

    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    SYSCFG->EXTICR[3] &= ~SYSCFG_EXTICR4_EXTI13_Msk;
    SYSCFG->EXTICR[3] |= SYSCFG_EXTICR4_EXTI13_PC;

    EXTI->IMR |= EXTI_IMR_MR13;
    EXTI->FTSR |= EXTI_FTSR_TR13;

    NVIC_EnableIRQ(EXTI15_10_IRQn);


    volatile uint32_t conter = 0;
    while(1){
    	conter++;
    }
}
