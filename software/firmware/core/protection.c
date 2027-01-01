#include "protection.h"

uint32_t prot_fast(const prot_limits_t *l, abc_t i, float vdc)
{
    uint32_t f = 0;

    if (!(fabsf(i.a) < l->i_trip && fabsf(i.b) < l->i_trip && fabsf(i.c) < l->i_trip)) {
        f |= FAULT_OVERCURRENT;
    }
    if (!(vdc < l->v_ov)) {
        f |= FAULT_OVERVOLTAGE;
    }
    if (!(vdc > l->v_uv)) {
        f |= FAULT_UNDERVOLTAGE;
    }
    return f;
}

uint32_t prot_temp(const prot_limits_t *l, float t_mos, float t_motor)
{
    uint32_t f = 0;

    /* Di bawah -30 C berarti NTC putus. */
    if (!(t_mos < l->t_mos_max && t_mos > -30.0f)) {
        f |= FAULT_TEMP_MOS;
    }
    if (!isnan(t_motor) && !(t_motor < l->t_motor_max && t_motor > -30.0f)) {
        f |= FAULT_TEMP_MOTOR;
    }
    return f;
}
