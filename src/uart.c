#include "uart.h"
#include "gpio.h"
#include "rcc.h"



// USART2 transmit driver (polling, 115200 baud, 8N1)
// TX on PA2 (AF7), routed to the ST-LINK virtual COM port on the Nucleo.
//
// Register map (RM0390, USART registers):
//   SR   0x00  bit 7 TXE: data register empty
//   DR   0x04  bits 0-7: byte to send
//   BRR  0x08  baud rate divider
//   CR1  0x0C  bit 3 TE (transmitter), bit 13 UE (USART enable)

// USART2 base address (RM0390, memory map, APB1)
static const uintptr_t usart2_base = 0x40004400u;


void usart2_init(void)
{
    // clocks first: registers ignore writes while their clock is off
    rcc_set_bit_on(GPIO_PA);
    rcc_uart2_set_bit_on();

    // hand PA2 over to USART2 (AF7, see DS10693 alternate function table)
    gpio_set_mode(GPIO_PA, 2, FUNCTION_MODE);
    gpio_set_alternate_function(GPIO_PA, 2, 7);

    uintptr_t brr_address = usart2_base + 0x08u;
    volatile uint32_t *brr = (volatile uint32_t *) brr_address;

    // 16 MHz / (16 * 115200) = 8.68 -> mantissa 8, fraction 0.68 * 16 = 11
    // 0x8B = 8.6875 -> 115108 baud (0.08 % off, fine)
    // must be recalculated when the APB1 clock changes (e.g. PLL)
    *brr = 0x8Bu;

    uintptr_t cr1_address  = usart2_base + 0x0Cu;
    volatile uint32_t *cr1 = (volatile uint32_t *) cr1_address;

    // TE + UE: transmitter on, USART on
    *cr1 |= (uint32_t)1u << 3 | (uint32_t)1u << 13;

    return;
}


// sends one byte, returns 0 on success, 1 on timeout
uint8_t usart2_send(uint8_t bits)
{
    uintptr_t sr_address = usart2_base + 0x00u;
    volatile uint32_t *sr = (volatile uint32_t *) sr_address;

    uintptr_t dr_address = usart2_base + 0x04u;
    volatile uint32_t *dr = (volatile uint32_t *) dr_address;

    uint8_t txe_state = 0;

    uint32_t fail_counter = 0;

    // wait until DR is free; read SR inside the loop to see fresh hardware state
    while (txe_state != 1)
    {
        uint32_t sr_value = *sr;
        txe_state = (sr_value >> 7u) &1u;

        // timeout: never hang forever if the USART is dead (e.g. no clock)
        // loop count, so the real time depends on CPU speed; keep it generous
        if (fail_counter >= 100000u)
        {
            return 1;
        }


        fail_counter++;
    }

    *dr = bits;

    return 0;
}


// sends a '\0'-terminated string, returns 0 on success, 1 on the first timeout
uint8_t usart2_send_string(const char *usart2_string)
{
    while (*usart2_string != '\0')
    {
        uint8_t usart2_letter = usart2_send(*usart2_string);

        if (usart2_letter == 1u)
        {
            return 1;
        }

        usart2_string++;
    }

    return 0;
}

uint8_t usart2_send_number(const uint16_t usart2_number)
{
    for (uint16_t divisor = 10000u; divisor > 0u; divisor = divisor / 10u)
    {
        uint16_t digit = usart2_number / divisor % 10u + '0';

        uint8_t usart_digit = usart2_send(digit);

        if (usart_digit == 1)
        {
            return 1;
        }
    }

    return 0;
}