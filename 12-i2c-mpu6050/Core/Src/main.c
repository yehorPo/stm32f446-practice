#include "bsp.h"
#include <stdio.h>

int main(void)
{
    setup_usart2();
    setup_tim2();
    setup_i2c1();

    i2c_write_register(0x68, 0x6B, 0x00); // Wake up MPU6050 by writing 0 to PWR_MGMT_1 register
    uint8_t value = i2c_read_register(0x68, 0x6B); // Read PWR_MGMT_1 register from MPU6050
    printf("PWR_MGMT_1: 0x%02X\r\n", value); 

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
        if (tick_100ms) {
            int16_t accel_x = (int16_t)(i2c_read_register(0x68, 0x3B) << 8 | i2c_read_register(0x68, 0x3C));
            int16_t accel_y = (int16_t)(i2c_read_register(0x68, 0x3D) << 8 | i2c_read_register(0x68, 0x3E));
            int16_t accel_z = (int16_t)(i2c_read_register(0x68, 0x3F) << 8 | i2c_read_register(0x68, 0x40));
            printf("Accel: %d, %d, %d\r\n", accel_x, accel_y, accel_z);

            tick_100ms = false;
        }
    }
}
