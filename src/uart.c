#include "uart.h"
#include "gpio.h"
#include "rcc.h"



// Was	Wo
// USART2 Basis	0x40004400
// USART_SR	0x00, Bit 7 TXE
// USART_DR	0x04, Bits 0–7
// USART_BRR	0x08, Wert 0x8B
// USART_CR1	0x0C, Bit 3 TE, Bit 13 UE
// PA2	FUNCTION_MODE + AF7
// Takt	rcc_uart2_set_bit_on() + GPIOA

static const uintptr_t usart2_base = 0x40004400u;


void usart2_init(void)
{
    rcc_set_bit_on(GPIO_PA);
    rcc_uart2_set_bit_on();
    gpio_set_mode(GPIO_PA, 2, FUNCTION_MODE);
    gpio_set_alternate_function(GPIO_PA, 2, 7);


    uintptr_t brr_address = usart2_base + 0x08u;
    volatile uint32_t *brr = (volatile uint32_t *) brr_address;

    *brr = 0x8Bu;

    uintptr_t cr1_address  = usart2_base + 0x0Cu;
    volatile uint32_t *cr1 = (volatile uint32_t *) cr1_address;

    *cr1 |= (uint32_t)1u << 3 | (uint32_t)1u << 13;

    return;
}


uint8_t usart2_send(uint8_t bits)
{
    uintptr_t sr_address = usart2_base + 0x00u;
    volatile uint32_t *sr = (volatile uint32_t *) sr_address;

    uintptr_t dr_address = usart2_base + 0x04u;
    volatile uint32_t *dr = (volatile uint32_t *) dr_address;

    uint8_t txe_state = 0;

    uint32_t fail_counter = 0;

    while (txe_state != 1)
    {
        uint32_t sr_value = *sr;
        txe_state = (sr_value >> 7u) &1u;

        if (fail_counter >= 100000u)
        {
            return 1;
        }


        fail_counter++;
    }

    *dr = bits;

    return 0;
}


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