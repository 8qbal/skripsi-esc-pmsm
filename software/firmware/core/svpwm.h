/* SVPWM dengan injeksi min-max. Setara dengan SVPWM tujuh segmen simetris. */
#ifndef SVPWM_H
#define SVPWM_H

#include "foc_math.h"

/* duty[] adalah porsi waktu switch high-side menyala, 0..1. */
void svpwm(ab_t v, float vdc, float duty[3]);

#endif
