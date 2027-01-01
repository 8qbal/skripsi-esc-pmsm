#include "temperature.h"
#include <math.h>
#include "board_besc.h"

static float ntc(float r)
{
    return 1.0f / (logf(r / BOARD_NTC_R25) / BOARD_NTC_BETA + 1.0f / 298.15f) - 273.15f;
}

float temp_mosfet(uint16_t raw)
{
    float x = fmaxf((float)raw, 1.0f);
    return ntc(fmaxf(BOARD_NTC_PULL * (BOARD_ADC_FULL / x - 1.0f), 1.0f));
}

float temp_motor(uint16_t raw)
{
#if BOARD_TMOT_TYPE == TMOT_NONE
    (void)raw;
    return NAN;
#else
    float x = fminf((float)raw, BOARD_ADC_FULL - 1.0f);
    float r = BOARD_TMOT_PULL * x / (BOARD_ADC_FULL - x);
#if BOARD_TMOT_TYPE == TMOT_KTY83
    /* R = 1000 (1 + A dT + B dT^2), dT terhadap 25 C. */
    const float a = 7.88e-3f, b = 1.937e-5f;
    float disc = fmaxf(a * a - 4.0f * b * (1.0f - r / 1000.0f), 0.0f);
    return 25.0f + (-a + sqrtf(disc)) / (2.0f * b);
#else
    return ntc(fmaxf(r, 1.0f));
#endif
#endif
}
