/* Transformasi dan fungsi matematika FOC. Murni C, tanpa ketergantungan hardware.
 * Persamaan mengacu ke Bab 2 (Clarke, Park, inverse Park, inverse Clarke). */
#ifndef FOC_MATH_H
#define FOC_MATH_H

#include <math.h>
#include <stdbool.h>

#define PI_F      3.14159265f
#define TWO_PI_F  6.28318531f
#define SQRT3_F   1.73205081f
#define DEG_F     (PI_F / 180.0f)

typedef struct { float a, b, c; } abc_t;
typedef struct { float alpha, beta; } ab_t;
typedef struct { float d, q; } dq_t;
typedef struct { float s, c; } sincos_t;

static inline float clampf(float x, float lo, float hi)
{
    return x < lo ? lo : (x > hi ? hi : x);
}

/* Gerakkan x menuju target paling jauh sebesar step. */
static inline float slewf(float x, float target, float step)
{
    return x + clampf(target - x, -step, step);
}

/* Bungkus sudut ke [-pi, pi). */
static inline float wrap_pi(float x)
{
    return x - TWO_PI_F * floorf((x + PI_F) / TWO_PI_F);
}

sincos_t fast_sincos(float x);

/* Clarke amplitude invariant untuk ia + ib + ic = 0. */
static inline ab_t clarke(abc_t i)
{
    return (ab_t){ i.a, (i.a + 2.0f * i.b) / SQRT3_F };
}

static inline dq_t park(ab_t x, sincos_t t)
{
    return (dq_t){ x.alpha * t.c + x.beta * t.s, -x.alpha * t.s + x.beta * t.c };
}

static inline ab_t inv_park(dq_t x, sincos_t t)
{
    return (ab_t){ x.d * t.c - x.q * t.s, x.d * t.s + x.q * t.c };
}

#endif
