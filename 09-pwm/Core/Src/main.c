#include "bsp.h"
#include <stdio.h>

int main(void)
{
    setup_usart2();
    setup_pwm();

    while(1){
        uint8_t c;
        if (usart_buffer_read(&c)) {
            if (c == '\r') {
                send_string("\r\n");
                printf("Buffer lost count: %lu\r\n", usart_buffer_lost_count);
            } else {
                send_char(c);
            }
        }
    }
}
