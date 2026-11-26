# STM32 software PWM on PC13

This firmware drives the onboard active-low LED on a Black Pill with an STM32F401CC. TIM2 supplies one update every 100 µs with a 16 MHz timer clock. The main loop counts 100 updates per PWM period and turns the LED on for 25 of them. The resulting PWM frequency is 100 Hz, with the LED on for 25% of each period.

## Build

Install the Arm bare-metal GCC toolchain with `arm-none-eabi-gcc` and `arm-none-eabi-objcopy`, and run these commands from the project directory:

```sh
mkdir -p deps
git clone --depth 1 --branch v2.6.12 https://github.com/STMicroelectronics/cmsis-device-f4.git deps/cmsis-device-f4
git clone --depth 1 --branch 5.9.0 https://github.com/ARM-software/CMSIS_5.git deps/CMSIS_5
sh build.sh
```

The build produces `build/led_breathe.elf` and `build/led_breathe.bin`. To reuse existing CMSIS checkouts, set `STM32_CMSIS_DEVICE` and `ARM_CMSIS` to their absolute paths when invoking the script.

## Flash over USB DFU

Enter the STM32 bootloader by holding BOOT0 while pressing RESET. With `dfu-util` installed, run:

```sh
sudo dfu-util -d 0483:df11 -a 0 -s 0x08000000 -D build/led_breathe.bin
```

After a successful download, reset the board with BOOT0 released. To compare brightness levels, change `slot < 25` to `slot < 75`, rebuild, and flash again.
