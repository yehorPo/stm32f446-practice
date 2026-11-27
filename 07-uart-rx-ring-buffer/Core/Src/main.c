#include "bsp.h"
#include <stdio.h>
#include <string.h>
#define BUFFER_SIZE 32

int main(void)
{   
    init_board();
    setup_usart2();
    setup_usart1();
    init_systick();

    uint8_t buffer[BUFFER_SIZE];
    size_t buffer_index = 0;
    bool buffer_full = false;

    while(1){
        uint8_t c;
        if (usart_buffer_read(&c)) {
            if (c == '\r') {
                if (buffer_full) {
                    send_string("?\r\n");
                    buffer_full = false;
                    } else {
                        buffer [buffer_index] = '\0';
                        if (strcmp((const char*)buffer, "on") == 0) {
                            led_on();
                        } else if (strcmp((const char*)buffer, "off") == 0) {
                            led_off();
                        } else {
                            send_string("?\r\n");
                        }
                    }
                    buffer_index = 0;
                    send_string("\r\n");
                    printf("Buffer lost count: %lu\r\n", usart_buffer_lost_count);
            } else {
                if (buffer_index < BUFFER_SIZE - 1) {
                send_char(c);
                buffer[buffer_index] = c;
                buffer_index++;
                } else {
                    buffer_full = true;
                }
            }
        }

        volatile uint32_t count = 0;
        for (volatile uint32_t i = 0; i < 32000; i++) {
           count++;
        }
    }
}
