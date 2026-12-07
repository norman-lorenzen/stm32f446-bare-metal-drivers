#ifndef RCC_H
#define RCC_H

#include "gpio.h"

#include <stdint.h>


uint8_t rcc_set_bit_on(gpio_port_set gpio_port);
uint8_t rcc_uart2_set_bit_on(void);
uint8_t rcc_plli2s(void);
uint8_t rcc_adc1(void);


#endif