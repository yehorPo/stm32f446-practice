#include "bsp.h"
#include <stdio.h>
#include <math.h>
#define CLOCK_STEP 10
#define ALPHA 0.98f
#define KALMAN_R_ACCEL_VAR 0.06f
#define KALMAN_Q_GYRO_VAR 0.1f
#define KALMAN_P0 0.0003f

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

bool read_gyro(int16_t* gyro) {
	uint8_t data[2];
	if (!i2c_read_register(&data[0], MPU6050_ADDRESS, 0x43)) return false;
	if (!i2c_read_register(&data[1], MPU6050_ADDRESS, 0x44)) return false;
	gyro[0] = (int16_t)((data[0] << 8) | data[1]);

	if (!i2c_read_register(&data[0], MPU6050_ADDRESS, 0x45)) return false;
	if (!i2c_read_register(&data[1], MPU6050_ADDRESS, 0x46)) return false;
	gyro[1] = (int16_t)((data[0] << 8) | data[1]);

	if (!i2c_read_register(&data[0], MPU6050_ADDRESS, 0x47)) return false;
	if (!i2c_read_register(&data[1], MPU6050_ADDRESS, 0x48)) return false;
	gyro[2] = (int16_t)((data[0] << 8) | data[1]);

	return true;
}

int main(void)
{
	setup_usart2();
	setup_tim2();
	setup_i2c1();
	setup_led();
	uint32_t last_clock_counter = 0;
	int32_t accel_data_sum[3] = {0, 0, 0};
	int32_t gyro_data_sum[3] = {0, 0, 0};
	float gyro_bias[3]  = {0, 0, 0};
	float gyro_y_degree = 0;
	float accel_y_start_degree = 0;
	int32_t data_count = 0;
	int32_t current_window_counter = 0;
	int32_t current_window_counter_errors = 0;
	bool read_success = false;
	bool calibration_completed = false;
	int32_t calibration_ticks = 0;
	wakeup_sensor();

	// calibration
	while(!calibration_completed) {
		uint32_t subseconds = clock_counter - last_clock_counter;
		uint32_t ticks_elapsed = subseconds / CLOCK_STEP;
		if (subseconds >= CLOCK_STEP) {
			last_clock_counter+= CLOCK_STEP * ticks_elapsed;
			 int16_t gyro_data[3];
			 int16_t accel_data[3];
			 
			 if (read_gyro(gyro_data) && read_accel(accel_data)) {
				gyro_data_sum[0] += gyro_data[0];
				gyro_data_sum[1] += gyro_data[1];
				gyro_data_sum[2] += gyro_data[2];

				accel_data_sum[0] += accel_data[0];
				accel_data_sum[1] += accel_data[1];
				accel_data_sum[2] += accel_data[2];

				calibration_ticks++;
			} else {
				wakeup_sensor();
			}

			if (calibration_ticks >= 200) {
				gyro_bias[0] = ((float)gyro_data_sum[0]) / (calibration_ticks * 131);
				gyro_bias[1] = ((float)gyro_data_sum[1]) / (calibration_ticks * 131);
				gyro_bias[2] = ((float)gyro_data_sum[2]) / (calibration_ticks * 131);

				accel_y_start_degree = atan2f(accel_data_sum[2], accel_data_sum[0]) * 57.3f;
				
				gyro_data_sum[0] = 0;
				gyro_data_sum[1] = 0;
				gyro_data_sum[2] = 0;

				accel_data_sum[0] = 0;
				accel_data_sum[1] = 0;
				accel_data_sum[2] = 0;

				calibration_completed = true;
			}
		}
	}
	
	float filter_y_degree = accel_y_start_degree;
	float kalman_filter_y_degree = accel_y_start_degree;
	float kalman_p = KALMAN_P0;
	printf("GYRO_BIAS(deg/s): X: %.2f, Y: %.2f, Z: %.2f\r\n", gyro_bias[0],  gyro_bias[1],  gyro_bias[2]);
	printf("timestamp(ms),acc_x(mg),acc_y(mg),acc_z(mg),gyro_x(deg/s),gyro_y(deg/s),gyro_z(deg/s),gyro_y_degree(deg),accel_y_degree(deg),filter(deg),kalman_filter(deg),kalman_gain,status\r\n");
 
	// main cycle
	while(1){
		uint32_t subseconds = clock_counter - last_clock_counter;
		uint32_t ticks_elapsed = subseconds / CLOCK_STEP;
		uint8_t c = 0;
		if(usart_buffer_read(&c)) {
			if (c == 's') {
				sleep_sensor();
			}
		}
		
		if (subseconds >= CLOCK_STEP) {
			last_clock_counter+= CLOCK_STEP * ticks_elapsed;
			int16_t accel_data[3];
			int16_t gyro_data[3];
			float kalman_gain = 0;

			if (read_accel(accel_data) && read_gyro(gyro_data)) {
				accel_data_sum[0] += accel_data[0];
				accel_data_sum[1] += accel_data[1];
				accel_data_sum[2] += accel_data[2];

				gyro_data_sum[0] += gyro_data[0];
				gyro_data_sum[1] += gyro_data[1];
				gyro_data_sum[2] += gyro_data[2];


				float gyro_current_degree = ((((float)gyro_data[1]) / 131) - gyro_bias[1]) * ((float)(CLOCK_STEP * ticks_elapsed) / 1000);
				float accel_current_degree = (atan2f(accel_data[2], accel_data[0]) * 57.3f);
				gyro_y_degree += gyro_current_degree;

				filter_y_degree =  ALPHA * (filter_y_degree + gyro_current_degree) + (1 - ALPHA) * accel_current_degree;
				
				float forecast = kalman_filter_y_degree + gyro_current_degree;
				kalman_p += KALMAN_Q_GYRO_VAR;
				kalman_gain = kalman_p / (kalman_p + KALMAN_R_ACCEL_VAR);

				kalman_filter_y_degree = forecast + (accel_current_degree - forecast) * kalman_gain;
				kalman_p = (1 - kalman_gain) * kalman_p;
				
				data_count++;
				read_success = true;
			} else {
				read_success = false;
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
				float avg_gyro[3] = {0, 0, 0};
				
				if (data_count > 0) {
					avg_accel[0] = (accel_data_sum[0] * 1000) / (data_count * 16384);
					avg_accel[1] = (accel_data_sum[1] * 1000) / (data_count * 16384);
					avg_accel[2] = (accel_data_sum[2] * 1000) / (data_count * 16384);

					avg_gyro[0] = ((float)gyro_data_sum[0]) / (data_count * 131);
					avg_gyro[1] = ((float)gyro_data_sum[1]) / (data_count * 131);
					avg_gyro[2] = ((float)gyro_data_sum[2]) / (data_count * 131);

					avg_gyro[0] -= gyro_bias[0];
					avg_gyro[1] -= gyro_bias[1];
					avg_gyro[2] -= gyro_bias[2];

					float accel_y_degree = atan2f(avg_accel[2], avg_accel[0]) * 57.3f;

					printf("%lu,%ld,%ld,%ld,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.5f,%ld\r\n", last_clock_counter, avg_accel[0], avg_accel[1], avg_accel[2],avg_gyro[0], avg_gyro[1], avg_gyro[2], gyro_y_degree, accel_y_degree, filter_y_degree, kalman_filter_y_degree, kalman_gain, current_window_counter_errors);
				} else {
					printf("%lu,,,,,,,,,,,,%ld\r\n", last_clock_counter, current_window_counter_errors);
				}
				accel_data_sum[0] = 0;
				accel_data_sum[1] = 0;
				accel_data_sum[2] = 0;
				
				gyro_data_sum[0] = 0;
				gyro_data_sum[1] = 0;
				gyro_data_sum[2] = 0;
				data_count = 0;
				current_window_counter = 0;
				current_window_counter_errors = 0;
			}
			if (read_success) {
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
		}
	}
}
