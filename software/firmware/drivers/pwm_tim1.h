/* PWM tiga fasa komplementer, center-aligned, memicu ADC di puncak counter. */
#ifndef PWM_TIM1_H
#define PWM_TIM1_H

#include <stdbool.h>

void pwm_init(void);
void pwm_start(void);

/* Terapkan hasil kendali. Mengembalikan false jika penulisan terlambat, yaitu
 * counter sudah melewati titik muat duty. */
bool pwm_apply(const float duty[3], bool gate_on);

#endif
