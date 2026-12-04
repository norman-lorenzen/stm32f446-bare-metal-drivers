#include "gpio.h"
#include "rcc.h"
#include "uart.h"


int main(void)
{
    usart2_init();
     
    rcc_set_bit_on(GPIO_PA);
    gpio_set_pin(GPIO_PA, 5, OFF);
    gpio_set_mode(GPIO_PA, 5, OUTPUT_MODE);

    uint8_t plli2s_return = rcc_plli2s();

    if (plli2s_return == 0)
    {
        gpio_set_pin(GPIO_PA, 5, ON);

        usart2_send_string("TEST BESTANDEN!");
    }
    else
    {
        usart2_send_string("TEST NICHT BESTANDEN!");
    }

    while (1)
    {
    }
}