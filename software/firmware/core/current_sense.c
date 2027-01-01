#include "current_sense.h"

void current_sense_init(current_sense_t *s, float amp_per_count)
{
    *s = (current_sense_t){ .amp_per_count = amp_per_count };
}

bool current_sense_calibrate(current_sense_t *s, const uint16_t raw[3], uint32_t n_total)
{
    if (s->ready) {
        return true;
    }
    for (int k = 0; k < 3; k++) {
        s->sum[k] += (float)raw[k];
    }
    if (++s->n < n_total) {
        return false;
    }
    for (int k = 0; k < 3; k++) {
        s->offset[k] = s->sum[k] / (float)s->n;
    }
    s->ready = true;
    return true;
}

bool current_sense_offset_ok(const current_sense_t *s, float mid, float tol)
{
    for (int k = 0; k < 3; k++) {
        if (fabsf(s->offset[k] - mid) > tol) {
            return false;
        }
    }
    return s->ready;
}

abc_t current_sense_read(const current_sense_t *s, const uint16_t raw[3],
                         const float duty[3], float duty_max_valid)
{
    float i[3];
    int top = 0;

    for (int k = 0; k < 3; k++) {
        i[k] = ((float)raw[k] - s->offset[k]) * s->amp_per_count;
        if (duty[k] > duty[top]) {
            top = k;
        }
    }
    if (duty[top] > duty_max_valid) {
        i[top] = -(i[(top + 1) % 3] + i[(top + 2) % 3]);
    }
    return (abc_t){ i[0], i[1], i[2] };
}
