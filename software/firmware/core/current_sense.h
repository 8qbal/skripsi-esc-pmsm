/* Konversi ADC ke arus fasa untuk shunt low-side, termasuk kalibrasi offset. */
#ifndef CURRENT_SENSE_H
#define CURRENT_SENSE_H

#include <stdint.h>
#include "foc_math.h"

typedef struct {
    float amp_per_count;   /* Bertanda. Negatif untuk shunt low-side papan ini. */
    float offset[3];
    float sum[3];
    uint32_t n;
    bool ready;
} current_sense_t;

void current_sense_init(current_sense_t *s, float amp_per_count);

/* Panggil saat gate mati. Mengembalikan true setelah n_total sampel terkumpul. */
bool current_sense_calibrate(current_sense_t *s, const uint16_t raw[3], uint32_t n_total);

/* True jika ketiga offset berada di sekitar tengah skala. */
bool current_sense_offset_ok(const current_sense_t *s, float mid, float tol);

/* duty[] harus duty yang aktif saat sampling. Jika duty tertinggi melewati
 * duty_max_valid, waktu hidup low-side fasa itu terlalu pendek untuk diukur,
 * sehingga arusnya dihitung dari dua fasa lain. */
abc_t current_sense_read(const current_sense_t *s, const uint16_t raw[3],
                         const float duty[3], float duty_max_valid);

#endif
