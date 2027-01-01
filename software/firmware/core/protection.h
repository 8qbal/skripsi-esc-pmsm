/* Pemeriksaan batas. Papan ini tidak punya trip arus di hardware, jadi
 * overcurrent hanya dideteksi di sini, satu kali tiap periode PWM. */
#ifndef PROTECTION_H
#define PROTECTION_H

#include <stdint.h>
#include "foc_math.h"

enum {
    FAULT_OVERCURRENT  = 1u << 0,
    FAULT_OVERVOLTAGE  = 1u << 1,
    FAULT_UNDERVOLTAGE = 1u << 2,
    FAULT_TEMP_MOS     = 1u << 3,
    FAULT_TEMP_MOTOR   = 1u << 4,
    FAULT_HALL         = 1u << 5,
    FAULT_OFFSET       = 1u << 6,
    FAULT_OVERSPEED    = 1u << 7,
    FAULT_STALL        = 1u << 8,
    FAULT_ISR_LATE     = 1u << 9,
    FAULT_HALL_CAL     = 1u << 10,
};

typedef struct {
    float i_trip, v_ov, v_uv;
    float t_mos_max, t_motor_max;   /* derajat C */
} prot_limits_t;

/* Pemeriksaan cepat. Nilai NaN dianggap melanggar batas. */
uint32_t prot_fast(const prot_limits_t *l, abc_t i, float vdc);

/* t_motor = NAN berarti sensor motor tidak dipakai. */
uint32_t prot_temp(const prot_limits_t *l, float t_mos, float t_motor);

#endif
