# stm32f446-bare-metal-drivers

Register-level drivers for the STM32F446 in C, written from scratch.
No HAL, no CubeMX, no vendor startup code: every line between reset and `main()` is part of this repo.

**Hardware:** NUCLEO-F446RE (Cortex-M4F, 512 kB flash, 128 kB RAM)

## Why

I am building a hardware synthesizer on this board and want to understand every layer of it:
clock tree, registers, interrupts, startup and memory layout.
The drivers are written with secure coding in mind (CERT C, MISRA C:2012) and validate every input
before touching a register.

## Status

| Module | What it does | Tested on hardware |
|---|---|---|
| `startup/stm32f446re.ld` | Memory layout (FLASH/RAM), sections `.isr_vector`, `.text`, `.rodata`, `.data`, `.bss` | ✅ |
| `startup/startup_stm32f446.c` | Vector table (SysTick + `Default_Handler`), `Reset_Handler` copies `.data`, zeroes `.bss`, calls `main()` | ✅ |
| `rcc` | Peripheral clocks (GPIO, USART2, ADC1), PLLI2S for audio (M = 8, N = 96, R = 5 → 38.4 MHz, exactly 48 kHz) | ✅ |
| `gpio` | Pin mode (`MODER`), set/reset pin (`BSRR`), read pin (`IDR`), alternate function (`AFRL`), ports A–D and H | ✅ |
| `systick` | 1 ms tick interrupt, `systick_get_tick()` for non-blocking timing | ✅ |
| `uart` | USART2 on PA2 (ST-LINK virtual COM port), 115200 baud, send byte/string/number, TX timeout | ✅ (`usart2_send_number` ⏳) |
| `adc` | ADC1 single conversion (polling), channel and sampling time selection, internal temperature sensor, EOC timeout | ⏳ |

**Next:** Makefile, I2S (audio output), DMA, NVIC, PLL (180 MHz), I2C (OLED).

## Example

`examples/button_blink`: the blue user button (PC13) toggles the green LED (PA5) between steady and blinking.

```c
rcc_set_bit_on(GPIO_PA);
gpio_set_mode(GPIO_PA, 5, OUTPUT_MODE);
gpio_set_pin(GPIO_PA, 5, ON);

systick_init();
uint32_t blink_start = systick_get_tick();
```

Blinking is non-blocking: the main loop compares `systick_get_tick()` with a stored timestamp
instead of waiting, so the button is read in every iteration.

More examples:

| Example | What it shows |
|---|---|
| `led_on` | Smallest possible program: clock, pin mode, LED on |
| `hello_world` | UART output, LD2 lights up if sending times out |
| `plli2s_test` | Starts the audio PLL and reports the result via UART and LD2 |
| `adc_temperature_sensor` | Reads the internal temperature sensor every 500 ms and prints the raw value (0–4095) |

## Build and flash

Toolchain: `arm-none-eabi-gcc` (e.g. from the STM32CubeIDE / STM32CubeCLT bundle) and `STM32_Programmer_CLI`.

```sh
arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -std=c17 -pedantic -Wall -Wextra -nostdlib \
  -T startup/stm32f446re.ld -I inc \
  examples/button_blink/main.c startup/startup_stm32f446.c src/gpio.c src/rcc.c src/systick.c \
  -o build/button_blink.elf

STM32_Programmer_CLI -c port=SWD -w build/button_blink.elf -v -rst
```

A Makefile is planned.

## Design notes

- **Input validation:** every public function checks port, pin and enum ranges and returns a status code (`0` = ok, `1` = rejected) instead of writing to an invalid address.
- **Safe defaults:** invalid modes fall back to input (the reset state), unhandled exceptions end in `Default_Handler`.
- **No dynamic memory**, all hardware addresses come from one table per peripheral.
- **Static analysis:** checked with `cppcheck --addon=misra`. Remaining deviations (e.g. rule 11.4, integer-to-pointer casts for memory-mapped registers) will be documented.

## References

- RM0390: STM32F446xx reference manual (GPIO, RCC, USART, ADC)
- DS10693: STM32F446xx datasheet (alternate function table, temperature sensor characteristics)
- PM0214: STM32 Cortex-M4 programming manual (SysTick, vector table)
- UM1724: STM32 Nucleo-64 user manual (LD2 = PA5, B1 = PC13)
- Joseph Yiu, *The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors*

## About

I am retraining as a software developer (Fachinformatiker Anwendungsentwicklung) with a focus on embedded security.
All code in this repository is written by me. I use an AI tutor (Claude) that asks questions and reviews my code
instead of writing it, similar to working with a mentor. Some code comments (e.g. the register maps in `uart.c` and `adc.c`)
and parts of this README were written with its help.

## License

MIT, see [LICENSE](LICENSE)
