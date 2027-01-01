#ifndef APP_H
#define APP_H

#include "drive.h"

extern drive_t g_drive;                         /* milik ADC_IRQHandler */
extern volatile uint32_t g_ticks;               /* naik tiap periode PWM */
extern volatile uint32_t g_isr_cycles_max, g_late;
extern float g_t_mos, g_t_motor;

void cli_init(void);
void cli_poll(void);        /* perintah dan telemetri, dari loop utama */

#endif
