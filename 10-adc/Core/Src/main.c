#include "bsp.h"
#include <stdio.h>

int main(void)
{
    setup_usart2();
    setup_pwm();
    setup_adc();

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

        if (read_adc_value) {
            read_adc_value = false;
            uint16_t adc_value = adc_read();
             // TIM2->CCR1 = (uint32_t)adc_value * PWM_PERIOD_TICKS / 4095;
            printf("ADC Value: %u, PWM Duty Cycle: %lu\r\n", adc_value, TIM2->CCR1);
        }
    }
}
