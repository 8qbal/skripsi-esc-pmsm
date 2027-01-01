/* Loop arus sumbu d dan q. Gain dihitung dengan pole-zero cancellation. */
#ifndef CURRENT_CTRL_H
#define CURRENT_CTRL_H

#include "pi.h"

typedef struct { pi_ctrl_t d, q; } current_ctrl_t;

/* Kp = alpha_c * L, Ki = alpha_c * R. */
void current_ctrl_tune(current_ctrl_t *c, float r, float ld, float lq, float alpha_c);
void current_ctrl_reset(current_ctrl_t *c);

/* v_max adalah batas besar vektor tegangan. Sumbu d mendapat prioritas supaya
 * field weakening tetap dapat mengatur i_d ketika tegangan hampir habis. */
dq_t current_ctrl_run(current_ctrl_t *c, dq_t ref, dq_t meas, float v_max, float dt);

#endif
