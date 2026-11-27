#include "stm32f4xx.h"

uint32_t boot_count = 7;
uint32_t ticks;

void blinker(void) {
	for(;;) {
		for (volatile int i = 0; i < 400000; i++) { }

		GPIOA->ODR |= GPIO_ODR_OD5;

		for (volatile int i = 0; i < 400000; i++) { }

		GPIOA->ODR &= ~GPIO_ODR_OD5;
	}
}

void buttonAction(void) {
	for(;;) {
		if (!(GPIOC->IDR & GPIO_IDR_ID13)) {   // 0 = натиснута (active-low)
			GPIOA->ODR |=  GPIO_ODR_OD5;
		} else {
			GPIOA->ODR &= ~GPIO_ODR_OD5;
		}
	}
}

int main(void)
{
	ticks = boot_count;
    RCC->AHB1ENR |= (RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOCEN);

    GPIOA->MODER &= ~GPIO_MODER_MODER5_Msk;      // очистити поле PA5
    GPIOC->MODER &= ~GPIO_MODER_MODER13_Msk;      // очистити поле PC13, а оскільки 00 це вхід, то так і лишаємо

    GPIOA->MODER |=  GPIO_MODER_MODER5_0;      // PA5 = вихід (01)

    buttonAction();
}
