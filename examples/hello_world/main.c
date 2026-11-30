#include "gpio.h"
#include "rcc.h"
#include "uart.h"
#include "systick.h"

int main(void)
{
    usart2_init();

    rcc_set_bit_on(GPIO_PA);
    gpio_set_pin(GPIO_PA, 5, OFF);
    gpio_set_mode(GPIO_PA, 5, OUTPUT_MODE);

    systick_init();
    uint32_t timer = systick_get_tick();

    while(1)
    {
        uint32_t timer_now = systick_get_tick();

        if (timer_now - timer >= 500u)
        {
            uint8_t usart2_fail = usart2_send('H');
            usart2_send('I');

            timer = timer_now;

            if (usart2_fail == 1u)
            {
                gpio_set_pin(GPIO_PA, 5, ON);
            }
        }
    }
}