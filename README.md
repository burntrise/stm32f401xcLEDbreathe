# STM32 LED brightness with ADC and software PWM

This firmware drives the onboard LED on an STM32F401CC Black Pill. It uses TIM2 for software PWM and samples the internal temperature sensor with ADC1. The ADC reading selects one of two LED duty cycles. The project uses C and CMSIS register definitions.

## What the LED does

The LED starts at 25% duty cycle. The first ADC conversion is scheduled after 500 ms. With the default threshold in `led_breathe.c`, each new reading selects one of these settings:

| Raw ADC reading | LED on-time per 10 ms period | Duty cycle |
| --- | ---: | ---: |
| Below 1000 | 2.5 ms | 25% |
| 1000 or above | 7.5 ms | 75% |

The threshold is a raw 12-bit ADC code. It can be adjusted after observing readings from the actual board.

## How the firmware works

```text
TIM2 counter (CNT) -> compare with target -> set PC13
TIM2 update (UIF)  -> count 50 periods   -> start ADC1 conversion
ADC1 result (DR)   -> compare with 1000  -> update target
```

1. **Set up the LED.** `led_init()` configures PC13 as an output. The onboard LED is active-low, so PC13 low turns it on and PC13 high turns it off.
2. **Run the timer.** With a 16 MHz TIM2 input clock, `PSC = 15` divides the clock by 16, giving a 1 µs counter tick. With `ARR = 9999`, `CNT` runs from 0 through 9999. The full PWM period is 10,000 ticks, or 10 ms (100 Hz).
3. **Set the LED level.** The main loop reads `TIM2->CNT` into `pos`. When `pos < target`, it turns the LED on. At and above `target` it turns the LED off. `target` is the on-time in microseconds.
4. **Schedule a measurement.** TIM2 sets `UIF` when the counter wraps. The loop clears the flag and counts one completed PWM period. Every 50 periods (500 ms), it sets `SWSTART` to start an ADC conversion.
5. **Use the result.** ADC1 is configured for internal channel 16 with a sampling time of 480 ADC clock cycles. The loop checks `EOC` while continuing to update the LED. Reading `ADC1->DR` takes the result and clears `EOC`. The comparison with 1000 updates `target` for the brightness setting.

The GPIO transitions are made by the main loop, so their timing depends on how quickly it polls the counter.

## Build

You need Git, a POSIX shell, and the Arm bare-metal toolchain (`arm-none-eabi-gcc` and `arm-none-eabi-objcopy`). For flashing you also need `dfu-util` and a USB data cable.

Run from the project directory:

```sh
mkdir -p deps
git clone --depth 1 --branch v2.6.12 https://github.com/STMicroelectronics/cmsis-device-f4.git deps/cmsis-device-f4
git clone --depth 1 --branch 5.9.0 https://github.com/ARM-software/CMSIS_5.git deps/CMSIS_5
sh build.sh
```

The script creates `build/led_breathe.elf` and `build/led_breathe.bin`. To reuse existing CMSIS checkouts, set `STM32_CMSIS_DEVICE` and `ARM_CMSIS` to their absolute paths when invoking the script.

## Flash over USB DFU

1. Hold BOOT0, press and release RESET, then release BOOT0.
2. Confirm that the device appears with `dfu-util -l`.
3. Write the firmware to internal flash:

   ```sh
   sudo dfu-util -d 0483:df11 -a 0 -s 0x08000000 -D build/led_breathe.bin
   ```

4. After the download succeeds, press RESET with BOOT0 released to start the firmware.

## Check both brightness levels

Change the number in `if (raw < 1000)` in `led_breathe.c`, rebuild, and flash each variant:

| Test threshold | Expected result after the first conversion |
| ---: | --- |
| 0 | 75% duty cycle |
| 4096 | 25% duty cycle |

These two thresholds exercise both outcomes over the entire 12-bit range (0–4095). Restore the original threshold of 1000 after the check.

The default build and both threshold variants compile successfully. The brightness comparison on hardware is pending.

## Reference

- [STM32F401 reference manual RM0368](https://www.st.com/resource/en/reference_manual/dm00096844.pdf) — ADC and general-purpose timers.
