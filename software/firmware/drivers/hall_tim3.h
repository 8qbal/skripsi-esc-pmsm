/* TIM3 mode antarmuka Hall: XOR ketiga sensor, selang transisi dalam mikrodetik. */
#ifndef HALL_TIM3_H
#define HALL_TIM3_H

#include "hall.h"

void hall_tim_init(void);
void hall_tim_read(hall_sample_t *s);   /* dipanggil dari satu konteks saja */

#endif
