# STM32F446RE bare-metal practice

Twelve small firmware projects for the **NUCLEO-F446RE** (Cortex-M4F, 180 MHz max, run here at 16 MHz HSI),
written in C at the **register level**. Peripherals are driven through CMSIS headers only
(`GPIOA->MODER`, `I2C1->SR1`, …); there is no HAL, except for one project that compares the two approaches.

The projects build on each other. They start with startup code and the vector table, then move through
interrupts, UART, timers, PWM, ADC and I2C. They end with a 100 Hz telemetry logger and
**sensor fusion** on an MPU-6050: gyro integration, a complementary filter and a scalar Kalman filter.

Each project was done as a practice task. The routine was: find the registers in the reference manual,
predict the result with numbers, build it, then check it with a logic analyzer, the debugger (SFR view,
Disassembly) or a CSV log. The measured numbers are listed below for each project.

> Code comments are partly in Ukrainian.
> Theory follows Miro Samek's course *Modern Embedded Systems Programming* (lessons 0–21).

---

## Hardware

| Item | Notes |
|---|---|
| NUCLEO-F446RE | STM32F446RET6, 512 KB Flash, 128 KB RAM; on-board ST-LINK/V2-1 with a virtual COM port |
| LD2 (green LED) | PA5 |
| B1 (user button) | PC13, active-low |
| WeAct DLA Mini logic analyzer | 24 MHz, 8 channels, used with PulseView |
| MPU-6050 (GY-521) | accelerometer + gyroscope + temperature sensor, I2C address `0x68` |
| HW-479 RGB module | common cathode |
| 10 kΩ potentiometer | for the ADC project |

### Wiring

| Signal | MCU pin | Nucleo header | Used in |
|---|---|---|---|
| MPU-6050 SCL | PB8 (I2C1, AF4, open-drain) | D15 | 12–15 |
| MPU-6050 SDA | PB9 (I2C1, AF4, open-drain) | D14 | 12–15 |
| MPU-6050 VCC / GND | 3V3 / GND | CN6 | 12–15 |
| Potentiometer wiper | PA0 (`ADC123_IN0`) | A0 | 10 |
| Potentiometer ends | 3V3 / GND | CN6 | 10 |
| RGB red | PB4 (TIM3_CH1, AF2) | CN10-27 | 14 |
| RGB green | PB5 (TIM3_CH2, AF2) | CN10-29 | 14 |
| RGB blue | PB1 (TIM3_CH4, AF2) | CN10-24 | 14 |
| UART copy for the logic analyzer | PA9 (USART1_TX, AF7) | D8 | 06 |

USART2 (PA2/PA3, AF7) goes to the PC through the ST-LINK virtual COM port at **115200 8N1**.
PA2 is not routed to the headers on this board (SB62 is off), so project 06 sends a copy of the stream
on USART1/PA9 for the logic analyzer.

---

## Toolchain, build and flash

- STM32CubeMX generates the project skeleton (Toolchain = CMake). The code is written in VS Code with the
  STM32Cube extension bundles: `arm-none-eabi-gcc`, CMake, Ninja and `STM32_Programmer_CLI`.
- Project 02 is an STM32CubeIDE project (`File → Import → Existing Projects into Workspace`).
  All the others are CMake projects.

```sh
cd 15-sensor-fusion
cmake --preset Debug
cmake --build --preset Debug
STM32_Programmer_CLI -c port=SWD -w build/Debug/NucleoEx21.elf -rst
```

Read the serial output (and save it to a CSV log):

```sh
screen -L -Logfile log.csv /dev/tty.usbmodem* 115200
```

### Own startup code

From project 02 on, the generated `startup_stm32f446xx.s` and `stm32f4xx_it.c` are replaced by a startup file
written in C, `Core/Startup/startup*.c`. It holds:

- the vector table as a `const` array of addresses in the `.isr_vector` section, with all 113 entries;
- `Reset_Handler`, which copies `.data`, zeroes `.bss`, calls `SystemInit()` and then `main()`;
- strong fault handlers that report through `assert_failed()`;
- every other handler as `__attribute__((weak, alias("Unused_Handler")))`, so that an unexpected interrupt
  lands in one known place instead of silently running into HardFault.

The CMake files exclude the generated files:

```cmake
list(FILTER PROJECT_SOURCES EXCLUDE REGEX "(startup_stm32f446xx\\.s|stm32f4xx_it\\.c)$")
```

Board code lives in `Core/Src/bsp.c` (setup functions and interrupt handlers). `main.c` runs a
foreground/background superloop: interrupt handlers only set flags, count ticks or fill buffers, and
`main()` does the work.

---

## Projects

| # | Folder | Topic | Key peripherals |
|---|---|---|---|
| 02 | [`02-own-startup`](02-own-startup) | Startup code in C, vector table, fault handlers | Core |
| 03–05 | [`03-05-systick-exti-cmake`](03-05-systick-exti-cmake) | SysTick interrupt, button via EXTI/NVIC, move to CMake | SysTick, SYSCFG, EXTI, NVIC |
| 06 | [`06-uart-tx`](06-uart-tx) | UART transmit, `printf` retarget | USART2, USART1 |
| 07 | [`07-uart-rx-ring-buffer`](07-uart-rx-ring-buffer) | Interrupt-driven RX, ring buffer, text commands | USART2 IRQ |
| 08 | [`08-timer`](08-timer) | Timer update event: polling, then interrupt | TIM2 |
| 09 | [`09-pwm`](09-pwm) | PWM on LD2, "breathing" LED | TIM2_CH1 |
| 10 | [`10-adc`](10-adc) | Potentiometer → ADC → LED brightness | ADC1, TIM2 |
| 11 | [`11-hal-blink`](11-hal-blink) | The same blink with HAL, for comparison | HAL GPIO, SysTick |
| 12 | [`12-i2c-mpu6050`](12-i2c-mpu6050) | I2C driver from scratch, MPU-6050 accelerometer | I2C1 |
| 13 | [`13-telemetry-logger`](13-telemetry-logger) | 100 Hz logger: averaging, CSV, I2C timeouts and bus recovery | I2C1, TIM2, USART2 |
| 14 | [`14-rgb-temperature`](14-rgb-temperature) | 3-channel PWM RGB LED shows temperature | TIM3 CH1/CH2/CH4 |
| 15 | [`15-sensor-fusion`](15-sensor-fusion) | Gyro + accel → complementary and Kalman filters | I2C1, FPU |

### 02 — Own startup code

- Replaces the assembly startup with `startup_ex8.c`: vector table, `Reset_Handler`, `.data`/`.bss` init.
- Strong fault handlers plus `Unused_Handler` with `weak, alias` for everything else; `assert_failed()` in `bsp.c`.
- Checked in the debugger: SP and PC are loaded by **hardware** from vector-table words 0 and 1 before the first
  instruction runs; the board also boots from the new startup after RESET without a debugger attached.

### 03–05 — SysTick, EXTI button, CMake

- LD2 toggles every 0.5 s from `SysTick_Handler` (measured in PulseView).
- Exception stack frame seen in the debugger: SP drops by 32 bytes, LR = `0xFFFFFFF9` (EXC_RETURN),
  IPSR = 15 inside SysTick.
- B1 button: SYSCFG `EXTICR` (port C) → EXTI line 13 (falling edge) → NVIC `EXTI15_10_IRQn` →
  `EXTI15_10_IRQHandler`, which clears the pending bit with `EXTI->PR = EXTI_PR_PR13` (the bit is `rc_w1`).
  IPSR = 56: exception number = IRQ number + 16.
- Moved from STM32CubeIDE to CMake + CLI flashing.

### 06 — UART TX

- USART2 at 115200 baud: `BRR = 0x8B` from 16 MHz APB1 gives 115 108 baud (−0.08 %).
- One `'U'` character captured in PulseView: 8.67 µs per bit, LSB first, 8N1.
- `printf` retargeted through `__io_putchar` (a weak symbol in `syscalls.c`); seen in practice: with stdout
  buffered and no `\n`, nothing is sent until the 1024-byte buffer fills.

### 07 — UART RX with a ring buffer

- Polling the receiver lost bytes: only `01` of a 20-character burst survived, with the overrun flag (ORE) set.
- `USART2_IRQHandler` → 32-byte single-producer / single-consumer ring buffer (`volatile size_t` indexes, `& MASK`
  wrap, the index is written last), so no critical section is needed.
- Line commands `on` / `off` toggle LD2. Stress test: 100 characters at full speed vs. ~28 ms of processing per
  line → 69 dropped (predicted beforehand), handled by counting losses instead of overwriting.

### 08 — Timer update event

- TIM2 (32-bit, 16 MHz on APB1): `PSC = 0`, `ARR = 7 999 999` → update every 500 ms; measured 499 ms (HSI RC accuracy).
- First by polling `UIF`, then with `TIM2_IRQHandler` (IRQ 28 → exception 44 → IPSR `0x2C`).
- `UIF` is `rc_w0`, so it is cleared with `TIM2->SR = ~TIM_SR_UIF`. A read-modify-write (`&=`) can erase other
  flags that are set between the read and the write.

### 09 — PWM

- TIM2_CH1 on PA5 (AF1), PWM mode 1 (`OC1M = 110`), preload on CCR1 (`OC1PE`), `UG` before `CEN`.
- 1 kHz / 25 % checked in PulseView (250 / 999 µs). The edge cases CCR1 = 0 and CCR1 > ARR were checked in the debugger.
- "Breathing" LED updated from the update interrupt. Without `OC1PE` you get visible glitches; brightness is
  stepped in signed arithmetic and clamped before it is written to the unsigned CCR1.

### 10 — ADC

- PA0 = `ADC123_IN0`, 12-bit, ADC clock 8 MHz (`ADCPRE` ÷2 in the common registers), single software-triggered
  conversion (`SWSTART` → `EOC` → `DR`).
- Knob readings 0 / 2060 / 4095 vs. predicted 0 / 2048 / 4095, noise ±5–10 LSB.
- The knob drives LD2 brightness: `CCR1 = adc * period / 4095` (multiply first, then divide).
- Raising the sampling time to 480 cycles (≈ 61.5 µs) did **not** reduce the noise; three one-variable-at-a-time
  experiments showed the noise comes from the setup, not from the sampling time or the LED.

### 11 — HAL blink (comparison)

- `HAL_GPIO_TogglePin` reads ODR and writes BSRR; `HAL_Delay` relies on `uwTick` from `HAL_IncTick()` in `SysTick_Handler`.
- `HAL_Delay(500)` waits 500…501 ms (+1 tick by design); measured 501 ms.
- Without `HAL_IncTick()` the delay never ends. Without a SysTick handler the interrupt lands in `Unused_Handler`.

### 12 — I2C driver and MPU-6050

- I2C1 at 100 kHz from 16 MHz APB1: `FREQ = 16`, `CCR = 80`, `TRISE = 17`; open-drain pins.
- `WHO_AM_I` = `0x68`; the whole transaction (START, address `0xD0`/`0xD1`, ACK, repeated START, STOP) matched
  the prediction in PulseView.
- Wrong address `0x50` → NACK (`SR1.AF`) and the bus stays held until a STOP is issued.
- The sensor is woken with `PWR_MGMT_1 = 0`; accelerometer registers `0x3B…0x40` are read as big-endian `int16_t`,
  scaled at 16 384 LSB/g. Measured |a| ≈ 1.02–1.03 g at rest in any orientation.

### 13 — Telemetry logger

- TIM2 interrupt every 1 ms → `clock_counter`. `main()` samples on a 10 ms grid
  (`last += STEP * ticks_elapsed`) and counts missed ticks instead of drifting.
- Budget calculated before the code was written: one 6-byte accel read ≈ 2.34 ms on I2C, one 32-character CSV
  line ≈ 2.77 ms on UART, together ≈ 5.1 ms of the 10 ms period. PulseView confirmed a 10.004 ms period.
- Averages 10 samples → one CSV line per 100 ms, in **integer mg** (an `int32_t` sum, multiplied before dividing):

  ```
  timestamp(ms),acc_x(mg),acc_y(mg),acc_z(mg),status
  ```

  `status` = number of failed operations in the 100 ms window (0…11). If no sample in the window succeeded,
  the data fields are left empty (shown as NaN in a spreadsheet).
- Robustness:
  - every flag wait in the I2C driver has a timeout (`wait_for_flag`, based on `clock_counter`);
  - on NACK / BERR / ARLO / BUSY the bus is recovered with STOP + `SWRST` + re-init, without a reset;
  - a found bug: a new START was requested while the previous STOP was still pending, which caused a double STOP.
    It is fixed with `wait_for_stop`;
  - the sensor's SLEEP bit is checked once per window, and the sensor is woken again if it went to sleep.
    Sending the UART command `s` puts it to sleep on purpose, for testing.
- LD2 status without delays: a 50 ms flash every second = OK, fast blinking = errors.
- Result: a loose sensor contact (~4 s of wiggling) produced error statuses, and data came back on its own without a reset.

### 14 — RGB LED and temperature

- TIM3 on three channels (CH1/CH2/CH4 → PB4/PB5/PB1, AF2): `PSC = 61`, `ARR = 255` → ≈ 1008 Hz with 8-bit duty.
- Gotcha: after reset PB4 is the JTAG `NJTRST` pin with a pull-up, so the red channel glows faintly until the pin is reconfigured.
- MPU-6050 temperature (`0x41`/`0x42`) converted without floats, in hundredths of a °C:
  `raw * 100 / 340 + 3653`, printed as `%ld.%02ld`.
- Colour goes from blue to red over 20…35 °C (R + B = 255). Measured: room 23.6–24.1 °C; a finger on the chip
  raised it to 29.5 °C in 20 s.

### 15 — Sensor fusion: gyro, accelerometer, complementary and Kalman filters

One tilt angle (rotation around the board's Y axis), updated every 10 ms.

- **Gyro.** 131 LSB/(°/s) at ±250 °/s; `DLPF_CFG = 3`. Bias is averaged over 200 samples at start-up.
  Angle = ∑ (rate − bias) × dt, where dt comes from the tick counter.
  - Drift without bias correction ≈ −375° in 2 min; with it ≈ 0.07° in 2 min.
  - Touching the board during calibration leaves a residual bias of ~0.1–0.2 °/s.
- **Accelerometer.** `atan2f(acc_z, acc_x) * 57.3f` (range −180…+180°). Predicted vs. measured in three positions:
  −8 / 83.5 / −96.5° ✔.
  - It is wrong during motion: taps moved it by 3–15°, while the gyro moved by ±0.3°.
- **FPU.** CP10/CP11 are enabled in `SystemInit` (`CPACR`). In the Disassembly, `57.3f` compiles to `vmul.f32`,
  while `57.3` (a double) calls the software routine `__muldf3`, because the M4 FPU is single-precision only.
- **Complementary filter.** `angle = α·(angle + Δgyro) + (1−α)·accel`, α = 0.98, τ = α·dt/(1−α) ≈ 0.49 s.
  The filter starts from the accelerometer angle of the calibration window.
- **Scalar Kalman filter.** State = angle; predict with the gyro (`P += Q`), correct with the accelerometer
  (`K = P/(P+R)`).
  - R is measured from a log at rest: the angle variance of the 10-sample average is 0.0060 °², so a single
    sample has R ≈ 0.06 °².
  - P₀ = R / 200 (the start angle is a 200-sample average).
  - The gain settles within ~0.3 s; after that the filter equals a complementary filter with α = 1 − K.

CSV (10 Hz, values averaged over the window; the filters themselves run at 100 Hz):

```
timestamp(ms),acc_x(mg),acc_y(mg),acc_z(mg),gyro_x(deg/s),gyro_y(deg/s),gyro_z(deg/s),
gyro_y_degree(deg),accel_y_degree(deg),filter(deg),kalman_filter(deg),kalman_gain,status
```

Measured results (board at rest, then taps on the table):

| | Steady K / α | σ at rest | Mean deviation on taps* | Max deviation on taps* |
|---|---|---|---|---|
| Accelerometer (10-sample average) | — | 0.08° | 2.6° | 19° |
| Complementary, α = 0.98 | 0.02 | **0.02–0.03°** | — (reference) | — |
| Kalman, Q = 0.001 °²/step | K = 0.121 (α ≈ 0.88) | 0.06° | 1.6° | 11.5° |
| Kalman, Q = 0.1 °²/step | K = 0.703 (α ≈ 0.30) | 0.21° | 1.8° | 15.6° |

\* Deviation from the complementary filter. The taps were not identical between the runs, so the table compares
filters within one run more reliably than across runs.

![Tilt angle over a 52 s run: rest, a slow tilt to 45° and back, then taps on the table](docs/fusion-run.svg)

All three angles follow a slow tilt. On taps, the averaged accelerometer jumps up to 19°, while the complementary
filter stays within about 1.5°.

![Taps on the table with Q = 0.001 and Q = 0.1, same scale](docs/fusion-taps-q.svg)

A larger Q means "trust the gyro less". K rises from 0.121 to 0.703, and the Kalman angle tracks single raw
accelerometer samples, so it ends up noisier than the 10-sample average shown in blue.

Conclusion: with constant Q and R, the scalar Kalman filter becomes a fixed-gain complementary filter after a few
steps. It is only better when Q and R change over time (for example, increasing R while |a| ≠ 1 g) or when it
estimates more states (angle **and** gyro bias). The code currently uses Q = 0.1 °², the value from the last
experiment.

---

## Lessons learned

These were the most useful bugs; each one was found on the hardware or in the debugger:

- `x & MASK == 1` and `(x & MASK) == 1` are both wrong for any bit except bit 0. A comparison in C returns 0 or 1,
  never a mask. Use `(x & MASK) != 0`.
- Status flags of type `rc_w0` are cleared with `REG = ~FLAG`, and `rc_w1` flags with `REG = FLAG`. Never with
  `|=` or `&=`: the read-modify-write erases flags that arrive between the read and the write.
- In BSRR a 0 bit means "don't touch". `BSRR = ~BS5` does not clear PA5; it sets every other pin of the port.
- Enable an interrupt **last**, after everything its handler touches has been set up.
- Elapsed time is always `now - start` in unsigned arithmetic, which stays correct across a `uint32_t` wrap
  (49.7 days at 1 ms per tick).
- `float` constants need an `f` suffix on a Cortex-M4, otherwise the code silently uses software double-precision routines.
