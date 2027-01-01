/* Field weakening dengan umpan balik tegangan (Bab 3, Subbab Field Weakening).
 *   dv  = k_v * Vdc/sqrt(3) - |v_dq|
 *   i_d* = PI(dv), dibatasi pada [-id_max, 0]                                  */
#ifndef FIELD_WEAKENING_H
#define FIELD_WEAKENING_H

#include "pi.h"

typedef struct {
    pi_ctrl_t pi;
    float k_v;        /* rasio ambang tegangan, < 1 */
    float id_max;     /* batas besar i_d negatif (A) */
    float v_filt;     /* |v_dq| terfilter (V) */
    float id_ref;     /* keluaran (A), selalu <= 0 */
    bool enabled;
} field_weakening_t;

void fw_reset(field_weakening_t *f);

/* Dipanggil tiap siklus loop arus. */
void fw_filter_voltage(field_weakening_t *f, dq_t v, float coeff);

/* Dipanggil pada loop kecepatan. Jika nonaktif, i_d* kembali ke nol bertahap. */
float fw_run(field_weakening_t *f, float vdc, float slew_a_per_s, float dt);

/* Batas i_q* setelah sebagian arus dipakai i_d*. */
float fw_iq_limit(float i_max, float id_ref);

/* Kecepatan listrik tertinggi (rad/s) agar sqrt(3)*lambda*w_e <= v_safe. */
float fw_speed_limit(float v_safe, float lambda);

#endif
