#ifndef ADC_H
#define ADC_H

#include <stdint.h>


uint8_t adc1_init(void);
uint8_t adc1_set_bit_on(void);
uint8_t adc1_select_channel(uint8_t channel);
uint8_t adc1_set_sampling_time(uint8_t channel, uint8_t sample_time);
uint8_t adc1_get_value(uint16_t *sensor_value);

#endif