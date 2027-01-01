/* Clock, GPIO dasar, gate disable, LED, watchdog, dan penghitung siklus. */
#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stdint.h>
#include "stm32f4xx.h"

/* PB5 tinggi = UCC21520 nonaktif. Papan punya pull-up, jadi gate mati saat reset. */
static inline void gate_driver_disable(void) { GPIOB->BSRR = GPIO_BSRR_BS5; }
static inline void gate_driver_enable(void)  { GPIOB->BSRR = GPIO_BSRR_BR5; }

/* Mematikan seluruh switch. Aman dipanggil dari konteks apa pun. */
static inline void gate_kill(void)
{
    gate_driver_disable();
    TIM1->BDTR &= ~TIM_BDTR_MOE;
}

void board_gate_safe(void);     /* panggil paling awal di main() */
bool board_clock_init(void);    /* false jika osilator HSE tidak hidup */
void board_gpio_init(void);
void board_watchdog_start(void);
static inline void board_watchdog_kick(void) { IWDG->KR = 0xAAAA; }
static inline void led_green(bool on) { GPIOB->BSRR = on ? GPIO_BSRR_BS0 : GPIO_BSRR_BR0; }
static inline void led_red(bool on)   { GPIOB->BSRR = on ? GPIO_BSRR_BS1 : GPIO_BSRR_BR1; }

void gpio_analog(GPIO_TypeDef *p, unsigned pin);
void gpio_output(GPIO_TypeDef *p, unsigned pin);
void gpio_af(GPIO_TypeDef *p, unsigned pin, unsigned af);

#endif
