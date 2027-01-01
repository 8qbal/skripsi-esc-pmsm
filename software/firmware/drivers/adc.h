/* Tiga ADC dipicu TIM1_TRGO bersamaan. Tiap ADC mengambil satu arus fasa lalu
 * satu besaran lambat. Selesai -> ADC_IRQHandler. */
#ifndef ADC_H
#define ADC_H

#include <stdint.h>

typedef struct { uint16_t cur[3], vbus, t_motor, t_mos; } adc_raw_t;

void adc_init(void);
void adc_read(adc_raw_t *r);    /* dari ADC_IRQHandler */

#endif
