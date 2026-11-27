#include "bsp.h"
#include <stdio.h>
#define CLOCK_STEP 10

bool read_accel(int16_t* accel) {
    uint8_t data[2];
    if (!i2c_read_register(&data[0], MPU6050_ADDRESS, 0x3B)) return false;
    if (!i2c_read_register(&data[1], MPU6050_ADDRESS, 0x3C)) return false;
    accel[0] = (int16_t)((data[0] << 8) | data[1]);

    if (!i2c_read_register(&data[0], MPU6050_ADDRESS, 0x3D)) return false;
    if (!i2c_read_register(&data[1], MPU6050_ADDRESS, 0x3E)) return false;
    accel[1] = (int16_t)((data[0] << 8) | data[1]);

    if (!i2c_read_register(&data[0], MPU6050_ADDRESS, 0x3F)) return false;
    if (!i2c_read_register(&data[1], MPU6050_ADDRESS, 0x40)) return false;
    accel[2] = (int16_t)((data[0] << 8) | data[1]);

    if ((accel[0] == 0) && (accel[1] == 0) && (accel[2] == 0)) {
        return false;
    } else {
        return true;
    }
}

bool read_temp(int16_t* temp) {
    uint8_t data[2];
    if (!i2c_read_register(&data[0], MPU6050_ADDRESS, 0x41)) return false;
    if (!i2c_read_register(&data[1], MPU6050_ADDRESS, 0x42)) return false;
    *temp = (int16_t)((data[0] << 8) | data[1]);
    return true;
}

int main(void)
{
    setup_usart2();
    setup_tim2();
    setup_i2c1();
    setup_led();
    setup_rgb();
    uint32_t last_clock_counter = 0;
    uint32_t missed_steps = 0;
    uint32_t processed_steps = 0;
    int32_t accel_data_sum[3] = {0, 0, 0};
    int32_t temp_data_sum = 0;
    int32_t accel_data_count = 0;
    int32_t current_window_counter = 0;
    int32_t current_window_counter_errors = 0;
    bool accel_read_success = false;
    wakeup_sensor();
    printf("timestamp(ms),acc_x(mg),acc_y(mg),acc_z(mg),temp(c),status\r\n");

    while(1){
        uint32_t subseconds = clock_counter - last_clock_counter;
        uint32_t ticks_elapsed = subseconds / CLOCK_STEP;
        
        if (subseconds >= CLOCK_STEP) {
            last_clock_counter+= CLOCK_STEP * ticks_elapsed;
            int16_t accel_data[3];
            int16_t temp_data = 0;
            missed_steps += ticks_elapsed - 1;
            processed_steps += 1;

            if (read_accel(accel_data) && read_temp(&temp_data)) {
                accel_data_sum[0] += accel_data[0];
                accel_data_sum[1] += accel_data[1];
                accel_data_sum[2] += accel_data[2];

                int32_t temp = temp_data;
                temp *= 100;
                temp /= 340;
                temp += 3653;
                temp_data_sum += temp;

                accel_data_count++;
                accel_read_success = true;
            } else {
                accel_read_success = false;
                current_window_counter_errors++;
                wakeup_sensor();
            }
            current_window_counter++;

            if (current_window_counter >= 10) {
                if (is_sensor_sleeping()) {
                    current_window_counter_errors++;
                    wakeup_sensor();
                }
                int32_t avg_accel[3] = {0, 0, 0};
                int32_t avg_temp = 0;
                int32_t temp_for_color = 0;
                if (accel_data_count > 0) {
                    avg_accel[0] = (accel_data_sum[0] * 1000) / (accel_data_count * 16384);
                    avg_accel[1] = (accel_data_sum[1] * 1000) / (accel_data_count * 16384);
                    avg_accel[2] = (accel_data_sum[2] * 1000) / (accel_data_count * 16384);
                    avg_temp = temp_data_sum / accel_data_count;

                    temp_for_color = avg_temp;
                    if (temp_for_color < 2000) {
                        temp_for_color = 2000;                  // colder than 20 °C → treat as 20 °C
                    } else if (temp_for_color > 3500) {
                        temp_for_color = 3500;                  // hotter than 35 °C → treat as 35 °C
                    }

                    uint8_t red  = (uint8_t)((temp_for_color - 2000) * 255 / 1500);
                    uint8_t blue = 255 - red;
                    set_rgb_color(red, 0, blue);

                    int32_t temp_0 = avg_temp % 100;
                    int32_t temp_1 = avg_temp / 100;

                    printf("%lu,%ld,%ld,%ld,%ld.%02ld,%ld\r\n", last_clock_counter, avg_accel[0], avg_accel[1], avg_accel[2], temp_1, temp_0, current_window_counter_errors);
                } else {
                    printf("%lu,,,,,%ld\r\n", last_clock_counter, current_window_counter_errors);
                } 
                accel_data_sum[0] = 0;
                accel_data_sum[1] = 0;
                accel_data_sum[2] = 0;
                temp_data_sum = 0;
                accel_data_count = 0;
                current_window_counter = 0;
                current_window_counter_errors = 0;
            }
            if (accel_read_success) {
                if (last_clock_counter % 1000 < 50 ) {
                    led_on();
                } else {
                    led_off();
                }
            } else {
                if (last_clock_counter % 100 == 0 ) {
                    led_xor();
                }
            }
            if (missed_steps + processed_steps >= 100) {
                missed_steps = 0;
                processed_steps = 0;
            }
        }
    }
}
