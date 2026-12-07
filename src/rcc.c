Mein STM32 hat jetzt den Takt für Audio.

Für den I2S-Ausgang an meinen PCM5102 brauche ich 48 kHz. Statt CubeMX das ausrechnen zu lassen, habe ich die PLLI2S-Werte selbst aus dem Reference Manual (RM0390) berechnet und die Register mit meinem eigenen RCC-Treiber gesetzt, ohne HAL.

Die Rechnung:
16 MHz (HSI) ÷ 8 = 2 MHz (M = 8)
2 MHz × 96 = 192 MHz (N = 96)
192 MHz ÷ 5 = 38,4 MHz (R = 5)
38,4 MHz ÷ 32 ÷ 25 = 48.000 Hz ✓ exakt, keine Abweichung

Der Test ist simpel: Wenn die PLL lockt, geht die LED an und über UART kommt „TEST BESTANDEN!“. Das kam beim ersten Versuch. 🙂

Als Nächstes kommt der I2S-Treiber, dann der erste Ton aus meinem eigenen Synth auf echter Hardware.

Link zum Code im ersten Kommentar.

#Embedded #STM32 #BareMetal #C #Audio#include "rcc.h"

static const uintptr_t rcc_base = 0x40023800u;

// GPIO A = 0, B = 1, C = 2, D = 3 and H = 7
// bits 4-6 belong to GPIOE-G, which the 64-pin F446RE does not have
static const uint8_t gpio_bits[GPIO_COUNT] = {0, 1, 2, 3, 7};


uint8_t rcc_set_bit_on(gpio_port_set gpio_port)
{
    // if lower or higher value as gpio_port enum
    // fail
    if ((gpio_port < GPIO_PA) || (gpio_port >= GPIO_COUNT))
    {
        return 1;
    }

    // set on ahb1enr address
    uintptr_t ahb1enr_address = rcc_base + 0x30u;

    // save variable ahb1enr_address
    volatile uint32_t *ahb1enr = (volatile uint32_t *) ahb1enr_address;

    // set bit A,B,C,D or H on
    *ahb1enr |= (uint32_t)1u << gpio_bits[gpio_port];

    return 0;
}


uint8_t rcc_uart2_set_bit_on(void)
{
    uintptr_t apb1enr_address = rcc_base + 0x40u;

    volatile uint32_t *apb1enr = (volatile uint32_t *) apb1enr_address;

    *apb1enr |= (uint32_t)1u << 17u;

    return 0;
}


uint8_t rcc_plli2s(void)
{
    uintptr_t cr_address = rcc_base;
    volatile uint32_t *cr = (volatile uint32_t *) cr_address;

    *cr &= ~((uint32_t)1u << 26u);

    uintptr_t plli2scfgr_address = rcc_base + 0x84u;
    volatile uint32_t *plli2scfgr = (volatile uint32_t *) plli2scfgr_address;

    // BIT 0-5
    *plli2scfgr &= ~((uint32_t)0x3Fu << 0u);
    *plli2scfgr |=  ((uint32_t)8u    << 0u);

    // BIT 6-14
    *plli2scfgr &= ~((uint32_t)0x1FFu << 6u);
    *plli2scfgr |=  ((uint32_t)96u    << 6u);

    // BIT 28-30
    *plli2scfgr &= ~((uint32_t)0x7u << 28u);
    *plli2scfgr |=  ((uint32_t)5u   << 28u);


    *cr |= (uint32_t)1u << 26u;

    uint8_t plli2s_ready = (*cr >> 27u) &1u;


    uint32_t fail_counter = 0;

    while (plli2s_ready != 1u)
    {
        plli2s_ready = (*cr >> 27u) &1u;


        if (fail_counter >= 100000u)
        {
            return 1;
        }

        fail_counter++;
    }
    return 0;
}

uint8_t rcc_adc1(void)
{
    uintptr_t apb2enr_address = rcc_base + 0x44u;
    volatile uint32_t *apb2enr = (volatile uint32_t *) apb2enr_address;

    //BIT 8
    *apb2enr &= ~((uint32_t)0x01u << 8u);
    *apb2enr |=  ((uint32_t)1u << 8u);

    return 0;
}