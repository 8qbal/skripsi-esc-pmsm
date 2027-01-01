/* Estimasi sudut dan kecepatan dari tiga sensor Hall.
 * Sudut tiap kombinasi Hall berasal dari tabel hasil kalibrasi, sehingga urutan
 * kabel dan pergeseran posisi sensor tidak perlu diketahui sebelumnya. */
#ifndef HALL_H
#define HALL_H

#include <stdint.h>
#include "foc_math.h"

#define HALL_HIST 6   /* rata-rata satu putaran listrik */

typedef struct {
    uint8_t state;          /* bit0 = U, bit1 = V, bit2 = W */
    bool edge;              /* ada transisi sejak pembacaan terakhir */
    bool timeout;           /* timer overflow, rotor dianggap diam */
    uint16_t interval_us;   /* selang dua transisi terakhir, berlaku jika edge */
    uint16_t elapsed_us;    /* waktu sejak transisi terakhir */
} hall_sample_t;

typedef struct {
    float center[8];        /* sudut listrik tengah sektor (rad) */
    bool calibrated;
    float w_interp_min;     /* ambang interpolasi (rad/s listrik) */

    uint8_t cur;            /* kombinasi valid terakhir, 0 = belum ada */
    int8_t dir;
    bool have_edge, stale;
    bool moving;            /* ada transisi sejak timeout terakhir, juga tanpa kalibrasi */
    float edge_angle;
    float pending_us;
    float h_ang[HALL_HIST], h_us[HALL_HIST];
    uint8_t n, head;
    uint8_t bad, mismatch, jumps;

    float theta;            /* sudut listrik (rad) */
    float w_e;              /* kecepatan listrik, rata-rata satu putaran (rad/s) */
    bool interpolating;
    bool error;             /* terkunci sampai hall_clear_error() */
    uint32_t edges;         /* jumlah transisi, 6 per putaran listrik */
} hall_t;

void hall_init(hall_t *h, float w_interp_min);
bool hall_set_table(hall_t *h, const float center[8]);   /* false jika tidak masuk akal */
void hall_clear_error(hall_t *h);
void hall_update(hall_t *h, const hall_sample_t *s);

#endif
