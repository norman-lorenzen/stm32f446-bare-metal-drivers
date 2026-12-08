#include "adc.h"
#include "rcc.h"

#include <stdint.h>
#include <stddef.h>

static const uintptr_t adc_base = 0x40012000u;

uint8_t adc1_init(void)
{
    uint8_t return_value = rcc_adc1();

    if (return_value == 1u)
    {
        return 1;
    }

    uintptr_t adc_cr2_address = adc_base + 0x08u;
    volatile uint32_t *adc_cr2 = (volatile uint32_t *) adc_cr2_address;

    *adc_cr2 |= ((uint32_t) 1u << 0u);

    return 0;
}


uint8_t adc1_set_bit_on(void)
{
    uintptr_t adc_ccr_address = adc_base + 0x04u + 0x300u;
    volatile uint32_t *adc_ccr = (volatile uint32_t *) adc_ccr_address;

    // put TSVREFE on
    *adc_ccr |= ((uint32_t)1u << 23u);

    return 0;
}


uint8_t adc1_select_channel(uint8_t channel)
{
    if (channel > 18u)
    {
        return 1;
    }   

    uintptr_t adc_sqr1_address = adc_base + 0x2cu;
    volatile uint32_t *adc_sqr1 = (volatile uint32_t *) adc_sqr1_address;

    uintptr_t adc_sqr3_address = adc_base + 0x34u;
    volatile uint32_t *adc_sqr3 = (volatile uint32_t *) adc_sqr3_address;

    // only one channel avaible -> 0000 = 1 CHANNEL
    *adc_sqr1 &= ~((uint32_t)0x0Fu << 20u);

    *adc_sqr3 &= ~((uint32_t)31u << 0u);
    *adc_sqr3 |=  ((uint32_t)channel << 0u);


    return 0;
}


uint8_t adc1_set_sampling_time(uint8_t channel, uint8_t sample_time)
{
    if ((channel < 10u) || (channel > 18u))
    {
        return 1;
    }

    if (sample_time > 7u)
    {
        return 1;
    }

    uintptr_t adc_smpr1_address = adc_base + 0x0cu;
    volatile uint32_t *adc_smpr1 = (volatile uint32_t *) adc_smpr1_address;

    uint32_t bit_shift = ((uint32_t)channel - 10u) * 3u;
    uint32_t mask      = (uint32_t) 7u << bit_shift;

    *adc_smpr1 &= ~mask;
    *adc_smpr1 |= (uint32_t)sample_time << bit_shift;

    return 0;
}

uint8_t adc1_get_value(uint16_t *sensor_value)
{
    if (sensor_value == NULL)
    {
        return 1;
    }

    uintptr_t adc_cr2_address = adc_base + 0x08u;
    volatile uint32_t *adc_cr2 = (volatile uint32_t *) adc_cr2_address;

    uintptr_t adc_sr_address = adc_base + 0x00u;
    volatile uint32_t *adc_sr = (volatile uint32_t *) adc_sr_address;

    uintptr_t adc_dr_address = adc_base + 0x4Cu;
    volatile uint32_t *adc_dr = (volatile uint32_t *) adc_dr_address;

    *adc_cr2 |= (uint32_t)1u << 30u;

    uint32_t fail_counter = 0u;


    uint8_t eoc_state = 0;

    while (eoc_state != 1u)
    {
        eoc_state = (*adc_sr >> 1u) &1u;

        if (fail_counter == 100000u)
        {
            return 1;
        }


        fail_counter++;
    } 

    *sensor_value = (uint16_t)(*adc_dr & 0xFFFu);

    return 0;
}