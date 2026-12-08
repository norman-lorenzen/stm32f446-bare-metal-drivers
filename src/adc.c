#include "adc.h"
#include "rcc.h"

#include <stdint.h>
#include <stddef.h>

// ADC1 driver (polling, single regular channel, 12 bit)
//
// Register map (RM0390, ADC registers):
//   SR     0x00  bit 1 EOC: end of conversion
//   SMPR1  0x0C  sampling time channel 10-18 (3 bit each)
//   CR2    0x08  bit 0 ADON, bit 30 SWSTART
//   SQR1   0x2C  bits 23-20 L: number of conversions - 1
//   SQR3   0x34  bits 4-0 SQ1: first channel in sequence
//   DR     0x4C  bits 11-0: result
//   CCR    0x304 (common, base + 0x300 + 0x04) bit 23 TSVREFE

// ADC1 base address (RM0390, memory map, APB2)
static const uintptr_t adc_base = 0x40012000u;


// clock on, then ADC on; returns 0 on success
uint8_t adc1_init(void)
{
    // clock first: registers ignore writes while their clock is off
    uint8_t return_value = rcc_adc1();

    if (return_value == 1u)
    {
        return 1;
    }

    uintptr_t adc_cr2_address = adc_base + 0x08u;
    volatile uint32_t *adc_cr2 = (volatile uint32_t *) adc_cr2_address;

    // ADON: switch the converter on
    *adc_cr2 |= ((uint32_t) 1u << 0u);

    return 0;
}


// switches the internal temperature sensor on (ADC1_IN18)
uint8_t adc1_set_bit_on(void)
{
    uintptr_t adc_ccr_address = adc_base + 0x04u + 0x300u;
    volatile uint32_t *adc_ccr = (volatile uint32_t *) adc_ccr_address;

    // put TSVREFE on
    *adc_ccr |= ((uint32_t)1u << 23u);

    return 0;
}


// selects the one channel to convert, returns 1 on invalid channel
uint8_t adc1_select_channel(uint8_t channel)
{
    // ADC1 has channels 0-18 (0-15 pins, 17 VREFINT, 18 temp sensor)
    if (channel > 18u)
    {
        return 1;
    }   

    uintptr_t adc_sqr1_address = adc_base + 0x2cu;
    volatile uint32_t *adc_sqr1 = (volatile uint32_t *) adc_sqr1_address;

    uintptr_t adc_sqr3_address = adc_base + 0x34u;
    volatile uint32_t *adc_sqr3 = (volatile uint32_t *) adc_sqr3_address;

    // L = 0000: exactly one conversion (L = count - 1)
    *adc_sqr1 &= ~((uint32_t)0x0Fu << 20u);

    // SQ1: channel number at sequence position 1
    *adc_sqr3 &= ~((uint32_t)31u << 0u);
    *adc_sqr3 |=  ((uint32_t)channel << 0u);


    return 0;
}


// sets the sampling time code (0-7) for channel 10-18
// 0: 3, 1: 15, 2: 28, 3: 56, 4: 84, 5: 112, 6: 144, 7: 480 ADC cycles
// temp sensor needs >= 10 us (DS10693): 16 MHz / 2 = 8 MHz -> 80 cycles -> 4
uint8_t adc1_set_sampling_time(uint8_t channel, uint8_t sample_time)
{
    // only SMPR1 for now; channel 0-9 (SMPR2, 0x10) later for the pots
    if ((channel < 10u) || (channel > 18u))
    {
        return 1;
    }

    // 3 bit field
    if (sample_time > 7u)
    {
        return 1;
    }

    uintptr_t adc_smpr1_address = adc_base + 0x0cu;
    volatile uint32_t *adc_smpr1 = (volatile uint32_t *) adc_smpr1_address;

    // channel 10 starts at bit 0, each channel 3 bits wide
    uint32_t bit_shift = ((uint32_t)channel - 10u) * 3u;
    uint32_t mask      = (uint32_t) 7u << bit_shift;

    *adc_smpr1 &= ~mask;
    *adc_smpr1 |= (uint32_t)sample_time << bit_shift;

    return 0;
}

// starts one conversion and waits for the result (0-4095)
// returns 0 on success, 1 on NULL pointer or timeout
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

    // SWSTART: start conversion
    *adc_cr2 |= (uint32_t)1u << 30u;

    uint32_t fail_counter = 0u;


    uint8_t eoc_state = 0;

    // wait for EOC; read SR inside the loop to see fresh hardware state
    while (eoc_state != 1u)
    {
        eoc_state = (*adc_sr >> 1u) &1u;

        // timeout: never hang forever if the ADC is dead (e.g. ADON missing)
        if (fail_counter == 100000u)
        {
            return 1;
        }


        fail_counter++;
    } 

    // keep only the 12 result bits, then narrow on purpose (INT31-C)
    *sensor_value = (uint16_t)(*adc_dr & 0xFFFu);

    return 0;
}