#ifndef UART_H
#define UART_H

#include <stdint.h>


void usart2_init(void);
uint8_t usart2_send(uint8_t bits);
uint8_t usart2_send_string(const char *usart2_string);

#endif