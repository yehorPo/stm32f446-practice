#include "stm32f4xx.h"
#include "bsp.h"
#include <stdio.h>

int main(void)
{   
    init_board();
    setup_usart2();
    setup_usart1();
    printf("Hello, Nucleo\r\n");
    init_systick();

    volatile unsigned long c = 0;

    while(1){
        if (tick_enabled) {
            printf("tick %lu\r\n", c);
            tick_enabled = 0;
            c++;
        }
    }
}
