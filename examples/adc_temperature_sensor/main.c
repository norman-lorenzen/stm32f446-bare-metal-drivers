#include "adc.h"
#include "uart.h"
#include "systick.h"


int main(void)
{
    adc1_init();
    usart2_init();

    adc1_set_bit_on();

    adc1_select_channel(18);
    adc1_set_sampling_time(18, 4);

    uint16_t sensor_value = 0;

    systick_init();
    uint32_t blink_start = systick_get_tick();

    while (1)
    {
        uint32_t blink_now = systick_get_tick();

        if ((blink_now - blink_start) >= 500)
        {
            adc1_get_value(&sensor_value);

            usart2_send_number(sensor_value);
            usart2_send_string("\r\n");

            blink_start = blink_now;
        }
    }
}