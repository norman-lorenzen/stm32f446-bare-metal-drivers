#include "adc.h"

#include <stdint.h>

static const uintptr_t adc_base = 0x40012000u;

uint8_t adc1_set_bit_on(void)
{
    uintptr_t adc_ccr_address = adc_base + 0x04u + 0x300u;
    volatile uint32_t *adc_ccr = (volatile uint32_t *) adc_ccr_address;

    // put TSVREFE on
    *adc_ccr |= ((uint32_t)1u << 23u);

    return 0;
}