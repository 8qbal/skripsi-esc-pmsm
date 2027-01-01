#include "hall.h"

#define SECTOR        (PI_F / 3.0f)
#define BAD_LIMIT     4      /* pembacaan 000/111 berturut-turut */
#define MISMATCH_LIM  4      /* status berubah tanpa capture timer */
#define JUMP_LIMIT    6

static void history_reset(hall_t *h)
{
    h->n = 0;
    h->head = 0;
    h->have_edge = false;
}

void hall_init(hall_t *h, float w_interp_min)
{
    *h = (hall_t){ .w_interp_min = w_interp_min };
}

bool hall_set_table(hall_t *h, const float center[8])
{
    /* Setiap sektor harus punya tepat satu tetangga sekitar +60 derajat. */
    h->calibrated = false;
    for (int a = 1; a <= 6; a++) {
        int next = 0;
        if (!isfinite(center[a])) {
            return false;
        }
        for (int b = 1; b <= 6; b++) {
            float d = wrap_pi(center[b] - center[a]);
            if (b != a && d > 35.0f * DEG_F && d < 85.0f * DEG_F) {
                next++;
            }
        }
        if (next != 1) {
            return false;
        }
    }
    for (int a = 1; a <= 6; a++) {
        h->center[a] = wrap_pi(center[a]);
    }
    h->calibrated = true;
    history_reset(h);
    return true;
}

void hall_clear_error(hall_t *h)
{
    h->error = false;
    h->bad = 0;
    h->jumps = 0;
}

static void on_transition(hall_t *h, uint8_t state, float us, bool us_valid)
{
    float diff = wrap_pi(h->center[state] - h->center[h->cur]);
    int8_t dir = diff > 0.0f ? 1 : -1;

    h->edges++;
    h->moving = true;
    if (!h->calibrated) {
        return;
    }
    if (fabsf(diff) > 90.0f * DEG_F) {      /* melompati sektor */
        if (++h->jumps >= JUMP_LIMIT) {
            h->error = true;
        }
        history_reset(h);
        return;
    }
    if (h->jumps > 0) {
        h->jumps--;
    }

    float edge = wrap_pi(h->center[h->cur] + 0.5f * diff);
    if (h->have_edge && dir == h->dir && us_valid && us > 0.0f) {
        h->h_ang[h->head] = fabsf(wrap_pi(edge - h->edge_angle));
        h->h_us[h->head] = us;
        h->head = (uint8_t)((h->head + 1) % HALL_HIST);
        if (h->n < HALL_HIST) {
            h->n++;
        }
    } else {
        history_reset(h);
    }
    h->dir = dir;
    h->edge_angle = edge;
    h->have_edge = true;
}

static void estimate(hall_t *h, float elapsed_us)
{
    if (!h->calibrated || h->cur == 0) {
        h->w_e = 0.0f;
        h->interpolating = false;
        return;
    }
    if (h->n == 0) {
        h->w_e = 0.0f;
        h->interpolating = false;
        h->theta = h->center[h->cur];
        return;
    }

    float ang = 0.0f, us = 0.0f;
    for (int k = 0; k < h->n; k++) {
        ang += h->h_ang[k];
        us += h->h_us[k];
    }
    int last = (h->head + HALL_HIST - 1) % HALL_HIST;
    float w_last = h->h_ang[last] / h->h_us[last] * 1e6f;
    float w_avg = ang / us * 1e6f;

    /* Jika transisi berikutnya terlambat, kecepatan pasti lebih rendah. */
    if (elapsed_us > 1.5f * h->h_us[last]) {
        float w_cap = SECTOR / elapsed_us * 1e6f;
        w_avg = fminf(w_avg, w_cap);
    }
    h->w_e = w_avg * (float)h->dir;

    float min = h->interpolating ? 0.8f * h->w_interp_min : h->w_interp_min;
    h->interpolating = h->n >= 2 && w_avg > min;
    if (h->interpolating) {
        float adv = fminf(w_last * elapsed_us * 1e-6f, SECTOR);
        h->theta = wrap_pi(h->edge_angle + adv * (float)h->dir);
    } else {
        h->theta = h->center[h->cur];
    }
}

void hall_update(hall_t *h, const hall_sample_t *s)
{
    if (s->timeout) {
        h->stale = true;
        h->moving = false;
        h->pending_us = 0.0f;
        history_reset(h);
    }
    if (s->edge) {
        h->pending_us += (float)s->interval_us;
    }

    if (s->state == 0 || s->state >= 7) {
        if (h->bad < BAD_LIMIT && ++h->bad >= BAD_LIMIT) {
            h->error = true;
        }
    } else {
        h->bad = 0;
        if (h->cur == 0) {
            h->cur = s->state;
        } else if (s->state != h->cur) {
            /* Pin dapat berubah sesaat sebelum capture tercatat. Tunggu sebentar. */
            bool missed = ++h->mismatch >= MISMATCH_LIM;
            if (s->edge || h->pending_us > 0.0f || missed) {
                on_transition(h, s->state, h->pending_us, !h->stale && !missed);
                h->cur = s->state;
                h->pending_us = 0.0f;
                h->mismatch = 0;
                h->stale = false;
            }
        } else {
            h->mismatch = 0;
        }
    }
    estimate(h, h->pending_us + (float)s->elapsed_us);
}
