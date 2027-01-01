/* USART3 (PB10 TX, PB11 RX) 500000 8N1, TX tidak memblokir. */
#ifndef UART3_H
#define UART3_H

#include <stdbool.h>
#include <stddef.h>

void uart_init(void);
bool uart_write(const char *s, size_t n);   /* false jika buffer penuh, tidak ada yang dikirim */
int uart_getc(void);                        /* -1 jika kosong */

#endif
