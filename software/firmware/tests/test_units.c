#include <string.h>
#include "check.h"
#include "drive.h"
#include "svpwm.h"
#include "board_besc.h"

static void test_math(void)
{
    for (float x = -20.0f; x < 20.0f; x += 0.013f) {
        sincos_t t = fast_sincos(x);
        NEAR(t.s, sin((double)x), 1e-5);
        NEAR(t.c, cos((double)x), 1e-5);
        NEAR(sin((double)wrap_pi(x)), sin((double)x), 1e-5);
    }
    /* Arus cos(theta + gamma) harus menjadi i_d = I cos(gamma), i_q = I sin(gamma). */
    for (float th = -3.0f; th < 3.0f; th += 0.1f) {
        float g = 1.1f, a = 10.0f;
        abc_t i = { a * cosf(th + g), a * cosf(th + g - TWO_PI_F / 3), a * cosf(th + g + TWO_PI_F / 3) };
        dq_t x = park(clarke(i), fast_sincos(th));
        NEAR(x.d, a * cosf(g), 1e-3);
        NEAR(x.q, a * sinf(g), 1e-3);
        ab_t ab = inv_park(x, fast_sincos(th));
        NEAR(ab.alpha, i.a, 1e-3);
    }
}

static void test_svpwm(void)
{
    float vdc = 72.0f, d[3];
    for (float th = 0.0f; th < 6.28f; th += 0.02f) {
        ab_t v = { vdc / SQRT3_F * cosf(th), vdc / SQRT3_F * sinf(th) };
        svpwm(v, vdc, d);
        float vb = -0.5f * v.alpha + SQRT3_F / 2 * v.beta;
        NEAR((d[0] - d[1]) * vdc, v.alpha - vb, 1e-3);   /* batas linier tercapai tanpa clipping */
        for (int k = 0; k < 3; k++) CHECK(d[k] >= 0.0f && d[k] <= 1.0f);
    }
    svpwm((ab_t){ 1, 1 }, 0.0f, d);
    NEAR(d[0], 0.5, 1e-6);
}

static void test_sense(void)
{
    current_sense_t s;
    current_sense_init(&s, BOARD_AMP_PER_COUNT);
    uint16_t mid[3] = { 2040, 2050, 2060 };
    for (int k = 0; k < 99; k++) CHECK(!current_sense_calibrate(&s, mid, 100));
    CHECK(current_sense_calibrate(&s, mid, 100));
    CHECK(current_sense_offset_ok(&s, 2047.5f, 100.0f));
    CHECK(!current_sense_offset_ok(&s, 2047.5f, 5.0f));
    float lo[3] = { 0.5f, 0.5f, 0.5f }, hi[3] = { 0.2f, 0.95f, 0.5f };
    /* Arus keluar inverter menurunkan keluaran INA240: 100 hitungan = 20,15 A. */
    uint16_t raw[3] = { 1940, 2100, 2110 };
    abc_t i = current_sense_read(&s, raw, lo, 0.8f);
    NEAR(i.a, 20.15, 0.01);
    NEAR(i.b, -10.07, 0.01);
    raw[1] = 0;     /* fasa B rusak, harus direkonstruksi */
    i = current_sense_read(&s, raw, hi, 0.8f);
    NEAR(i.b, -10.07, 0.01);
    NEAR(i.a + i.b + i.c, 0.0, 1e-4);
}

static void test_fw(void)
{
    field_weakening_t f = { .pi = { .kp = 0.2f, .ki = 50.0f }, .k_v = 0.9f, .id_max = 5.0f, .enabled = true };
    float vth = 0.9f * 60.0f / SQRT3_F;
    f.v_filt = vth - 1.0f;
    for (int k = 0; k < 500; k++) fw_run(&f, 60.0f, 200.0f, 1e-3f);
    NEAR(f.id_ref, 0.0, 1e-6);
    f.v_filt = vth + 1.0f;
    for (int k = 0; k < 20; k++) fw_run(&f, 60.0f, 200.0f, 1e-3f);
    CHECK(f.id_ref < -0.5f && f.id_ref > -5.0f);
    for (int k = 0; k < 2000; k++) fw_run(&f, 60.0f, 200.0f, 1e-3f);
    NEAR(f.id_ref, -5.0, 1e-5);
    f.v_filt = vth - 1.0f;
    for (int k = 0; k < 2000; k++) fw_run(&f, 60.0f, 200.0f, 1e-3f);
    NEAR(f.id_ref, 0.0, 1e-6);
    NEAR(fw_iq_limit(5.0f, -3.0f), 4.0, 1e-5);
    NEAR(fw_iq_limit(5.0f, -6.0f), 0.0, 1e-5);
    NEAR(fw_speed_limit(90.0f, 0.012f) * 0.012f * SQRT3_F, 90.0, 1e-3);
}

static const uint8_t SEQ[6] = { 1, 3, 2, 6, 4, 5 };
static void table(float *t)
{
    memset(t, 0, 8 * sizeof *t);
    for (int k = 0; k < 6; k++) t[SEQ[k]] = wrap_pi((float)k * PI_F / 3.0f + 0.2f);
}

static void hall_spin(hall_t *h, int *k, int dir, int edges, int us)
{
    for (int e = 0; e < edges; e++) {
        for (int t = 50; t < us; t += 50)
            hall_update(h, &(hall_sample_t){ .state = SEQ[*k], .elapsed_us = (uint16_t)t });
        *k = (*k + dir + 6) % 6;
        hall_update(h, &(hall_sample_t){ .state = SEQ[*k], .edge = true, .interval_us = (uint16_t)us });
    }
}

static void test_hall(void)
{
    hall_t h; float t[8]; int k = 0;
    hall_init(&h, 120.0f);
    table(t);
    CHECK(hall_set_table(&h, t));
    double w = M_PI / 3 / 500e-6;
    hall_spin(&h, &k, 1, 12, 500);
    NEAR(h.w_e, w, 1.0);
    CHECK(h.interpolating);
    NEAR(wrap_pi(h.theta - (h.center[SEQ[k]] - PI_F / 6)), 0.0, 1e-3);
    hall_update(&h, &(hall_sample_t){ .state = SEQ[k], .elapsed_us = 250 });
    NEAR(wrap_pi(h.theta - h.center[SEQ[k]]), 0.0, 1e-3);
    hall_update(&h, &(hall_sample_t){ .state = SEQ[k], .elapsed_us = 5000 });
    NEAR(wrap_pi(h.theta - (h.center[SEQ[k]] + PI_F / 6)), 0.0, 1e-3);   /* tidak melewati sektor */
    CHECK(h.w_e < 0.2 * w);

    hall_spin(&h, &k, -1, 1, 500);      /* balik arah: riwayat dibuang, tengah sektor */
    CHECK(!h.interpolating);
    hall_spin(&h, &k, -1, 12, 500);
    NEAR(h.w_e, -w, 1.0);
    NEAR(wrap_pi(h.theta - (h.center[SEQ[k]] + PI_F / 6)), 0.0, 1e-3);

    hall_update(&h, &(hall_sample_t){ .state = SEQ[k], .timeout = true });
    NEAR(h.w_e, 0.0, 1e-6);
    CHECK(!h.moving && !h.error);

    hall_update(&h, &(hall_sample_t){ .state = 7 });
    CHECK(!h.error);                    /* satu glitch ditoleransi */
    for (int n = 0; n < 5; n++) hall_update(&h, &(hall_sample_t){ .state = 7 });
    CHECK(h.error);

    t[3] = t[1];
    CHECK(!hall_set_table(&h, t));
    CHECK(!h.calibrated);
}

static void test_prot(void)
{
    prot_limits_t l = { .i_trip = 40, .v_ov = 95, .v_uv = 20, .t_mos_max = 100, .t_motor_max = 120 };
    abc_t ok = { 1, 2, -3 };
    CHECK(prot_fast(&l, ok, 60) == 0);
    CHECK(prot_fast(&l, (abc_t){ 0, -41, 0 }, 60) == FAULT_OVERCURRENT);
    CHECK(prot_fast(&l, (abc_t){ NAN, 0, 0 }, 60) == FAULT_OVERCURRENT);
    CHECK(prot_fast(&l, ok, 96) == FAULT_OVERVOLTAGE);
    CHECK(prot_fast(&l, ok, 10) == FAULT_UNDERVOLTAGE);
    CHECK(prot_temp(&l, 25, NAN) == 0);
    CHECK(prot_temp(&l, 101, NAN) == FAULT_TEMP_MOS);
    CHECK(prot_temp(&l, -60, NAN) == FAULT_TEMP_MOS);
    CHECK(prot_temp(&l, 25, 130) == FAULT_TEMP_MOTOR);
}

void test_units(void)
{
    test_math(); test_svpwm(); test_sense(); test_fw(); test_hall(); test_prot();
}
