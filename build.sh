#!/usr/bin/env sh
set -eu

cd "$(dirname "$0")"

stm32_device_dir=${STM32_CMSIS_DEVICE:-deps/cmsis-device-f4}
arm_cmsis_dir=${ARM_CMSIS:-deps/CMSIS_5}
stm32_templates="$stm32_device_dir/Source/Templates"

mkdir -p build

arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -std=gnu11 -Os \
    -Wall -Wextra -Werror -ffreestanding -ffunction-sections -fdata-sections \
    -DSTM32F401xC \
    -I"$stm32_device_dir/Include" \
    -I"$arm_cmsis_dir/CMSIS/Core/Include" \
    -nostdlib -Wl,--gc-sections -Tflash.ld \
    led_breathe.c init_hook.c \
    "$stm32_templates/gcc/startup_stm32f401xc.s" \
    "$stm32_templates/system_stm32f4xx.c" \
    -o build/led_breathe.elf

arm-none-eabi-objcopy -O binary build/led_breathe.elf build/led_breathe.bin
