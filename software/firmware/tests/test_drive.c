#include <stdlib.h>
#include "check.h"
#include "plant.h"
#include "motor_params.h"
#include "control_config.h"

int g_fail, g_count;
void test_units(void);

static drive_params_t sim_params(void)
{
    drive_params_t p = MOTOR_DEFAULTS;
    p.r = 0.010f; p.ld = 60e-6f; p.lq = 90e-6f; p.lambda = 0.012f; p.pole_pairs = 5;
    p.i_trip = 100; p.i_max = 50; p.i_low = 10; p.i_ol = 10;
    p.fw_id_max = 40; p.spd_kp = 0.02f; p.spd_ki = 0.05f;
    return p;
}

static void boot(plant_t *m, drive_t *d)
{
    drive_params_t p = sim_params();
    plant_init(m);
    drive_init(d, &MOTOR_DEFAULTS);
    plant_run(m, d, 0.25);
    CHECK(d->state == ST_IDLE);
    CHECK(drive_set_params(d, &p) == DRV_OK);
}

static void calibrate(plant_t *m, drive_t *d)
{
    CHECK(drive_start(d, ST_HALL_CAL, 0) == DRV_OK);
    plant_run(m, d, 9.5);
    CHECK(d->state == ST_IDLE && d->hall.calibrated);
    plant_run(m, d, 1.0);
}

static void test_interlocks(void)
{
    plant_t m; drive_t d;
    plant_init(&m);
    drive_init(&d, &MOTOR_DEFAULTS);
    CHECK(drive_start(&d, ST_PWM_TEST, 0) == DRV_ERR_STATE);    /* offset belum siap */
    plant_run(&m, &d, 0.25);
    CHECK(!d.out.gate_on);
    CHECK(drive_start(&d, ST_SPEED, 100) == DRV_ERR_PARAM);     /* parameter motor kosong */
    CHECK(drive_start(&d, ST_ID_HOLD, 0) == DRV_ERR_PARAM);
    CHECK(drive_start(&d, ST_PWM_TEST, 0) == DRV_OK);
    plant_run(&m, &d, 0.05);
    CHECK(d.out.gate_on && d.out.duty[1] == 0.5f);
    drive_stop(&d);
    CHECK(d.state == ST_IDLE && !d.out.gate_on);

    drive_params_t p = sim_params();
    CHECK(drive_set_params(&d, &p) == DRV_OK);
    CHECK(drive_start(&d, ST_SPEED, 100) == DRV_ERR_HALL);      /* belum dikalibrasi */
    CHECK(drive_enable_fw(&d, true) == DRV_ERR_STATE);
    p.fw_kv = 0.95f;
    CHECK(drive_set_params(&d, &p) == DRV_ERR_RANGE);
    p = sim_params(); p.i_max = NAN;
    CHECK(drive_set_params(&d, &p) == DRV_ERR_RANGE);
    p = sim_params(); p.v_safe = 99;
    CHECK(drive_set_params(&d, &p) == DRV_ERR_RANGE);
    m.w_m = 50;
    plant_run(&m, &d, 0.05);
    CHECK(drive_start(&d, ST_PWM_TEST, 0) == DRV_ERR_MOVING);
}

/* Urutan batas tegangan untuk power supply 30 V di README harus diterima. */
static void test_bench_limits(void)
{
    plant_t m; drive_t d;
    plant_init(&m);
    drive_init(&d, &MOTOR_DEFAULTS);
    plant_run(&m, &d, 0.25);
    drive_params_t p = d.p;
    p.v_regen_start = 33; CHECK(drive_set_params(&d, &p) == DRV_OK);
    p.v_regen_end = 36;   CHECK(drive_set_params(&d, &p) == DRV_OK);
    p.v_safe = 36;        CHECK(drive_set_params(&d, &p) == DRV_OK);
    p.v_ov = 40;          CHECK(drive_set_params(&d, &p) == DRV_OK);
    m.vdc = 30;
    plant_run(&m, &d, 0.01);
    CHECK(drive_start(&d, ST_PWM_TEST, 0) == DRV_OK);
    m.vdc = 41;
    plant_run(&m, &d, 0.001);
    CHECK((d.fault & FAULT_OVERVOLTAGE) && !d.out.gate_on);
}

static void test_id_hold(void)
{
    plant_t m; drive_t d;
    boot(&m, &d);
    CHECK(drive_start(&d, ST_ID_HOLD, 0) == DRV_OK);
    plant_run(&m, &d, 2.0);
    NEAR(d.i.d, 10.0, 0.3);
    NEAR(d.i_abc.a, 10.0, 0.3);
    NEAR(hypot(m.id, m.iq), 10.0, 0.3);     /* arus motor sebenarnya */
}

static void test_speed(void)
{
    plant_t m; drive_t d;
    boot(&m, &d);
    calibrate(&m, &d);
    /* Tabel harus cocok dengan pergeseran sensor pada model: sektor pertama (5). */
    NEAR(wrap_pi(d.hall.center[5] - (float)(m.hall_offset + M_PI / 6)), 0.0, 5 * M_PI / 180);

    CHECK(drive_start(&d, ST_SPEED, 1000) == DRV_OK);
    plant_run(&m, &d, 4);
    CHECK(d.state == ST_SPEED);
    NEAR(plant_rpm(&m), 1000, 20);
    NEAR(d.rpm, plant_rpm(&m), 20);
    CHECK(d.i_ref.d == 0.0f);
    drive_set_speed(&d, 2000);
    plant_run(&m, &d, 4);
    NEAR(plant_rpm(&m), 2000, 40);
    drive_set_speed(&d, -1000);
    plant_run(&m, &d, 6);
    CHECK(d.state == ST_SPEED);
    NEAR(plant_rpm(&m), -1000, 20);
    CHECK(m.i_peak < 60);
    drive_stop(&d);
    plant_run(&m, &d, 4);
    CHECK(d.state == ST_IDLE && !d.out.gate_on && d.fault == 0);

    /* Acuan berupa step, seperti skenario naskah. */
    drive_params_t p = sim_params(); p.ramp = 0;
    plant_run(&m, &d, 1);
    CHECK(drive_set_params(&d, &p) == DRV_OK);
    CHECK(drive_start(&d, ST_SPEED, 1000) == DRV_OK);
    plant_run(&m, &d, 4);
    NEAR(plant_rpm(&m), 1000, 20);
    /* Coast: gate mati tanpa fault. */
    CHECK(drive_coast(&d) == DRV_OK);
    plant_run(&m, &d, 0.01);
    CHECK(!m.gate && plant_rpm(&m) > 900);
}

static void test_field_weakening(void)
{
    plant_t m; drive_t d;
    boot(&m, &d);
    drive_params_t p = sim_params();
    p.lambda = 0;
    CHECK(drive_set_params(&d, &p) == DRV_OK);
    calibrate(&m, &d);
    CHECK(drive_start(&d, ST_SPEED, 500) == DRV_OK);
    CHECK(drive_enable_fw(&d, true) == DRV_ERR_PARAM);          /* lambda belum diukur */
    drive_stop(&d);
    plant_run(&m, &d, 4);
    p = sim_params();
    CHECK(drive_set_params(&d, &p) == DRV_OK);

    CHECK(drive_start(&d, ST_SPEED, 6400) == DRV_OK);
    plant_run(&m, &d, 8);
    double base = plant_rpm(&m);
    CHECK(d.state == ST_SPEED && d.i_ref.d == 0.0f);
    CHECK(base < 5700);                                         /* mentok tegangan */

    CHECK(drive_enable_fw(&d, true) == DRV_OK);
    float v_lim = MOD_MAX * 60.0f / SQRT3_F;
    drive_in_t in;
    bool over = false;
    for (int k = 0; k < 6 * PWM_HZ; k++) {
        plant_sample(&m, &in);
        drive_step(&d, &in);
        plant_advance(&m, &d.out);
        if (hypotf(d.v.d, d.v.q) > v_lim * 1.001f) over = true;
        if (hypotf(d.i_ref.d, d.i_ref.q) > 50.01f) over = true;
    }
    CHECK(!over);       /* |v| dan arus acuan tidak pernah melewati batas */
    CHECK(d.state == ST_SPEED);
    printf("FW (model karangan): %.0f rpm tanpa FW, %.0f rpm dengan FW, id %.1f A, |v| %.1f V (ambang %.1f)\n",
           base, plant_rpm(&m), (double)d.i.d, (double)d.fw.v_filt, 0.9 * 60 / sqrt(3));
    CHECK(plant_rpm(&m) > 1.05 * base);
    CHECK(d.i.d < -5.0f && d.i.d > -42.0f);
    CHECK(drive_coast(&d) == DRV_ERR_FW_ACTIVE);
    CHECK(drive_enable_fw(&d, false) == DRV_ERR_FW_ACTIVE);

    drive_set_speed(&d, 3000);
    plant_run(&m, &d, 5);
    NEAR(d.i_ref.d, 0.0, 1e-3);
    NEAR(plant_rpm(&m), 3000, 60);
    CHECK(d.state == ST_SPEED && d.fault == 0);

    /* Batas kecepatan dari back-EMF aman. */
    p.v_safe = 50;
    d.p.v_safe = 50;
    NEAR(drive_rpm_limit(&d) * 5 * 2 * M_PI / 60 * 0.012 * sqrt(3), 50, 0.01);
    drive_set_speed(&d, 7000);
    NEAR(d.rpm_target, drive_rpm_limit(&d), 1e-3);
}

static void test_faults(void)
{
    plant_t m; drive_t d, run;
    plant_t m_run;
    boot(&m, &d);
    calibrate(&m, &d);
    drive_start(&d, ST_SPEED, 1000);
    plant_run(&m, &d, 3);
    run = d; m_run = m;

    struct { const char *n; uint32_t f; } cases[] = {
        { "ov", FAULT_OVERVOLTAGE }, { "uv", FAULT_UNDERVOLTAGE }, { "oc", FAULT_OVERCURRENT },
        { "hall", FAULT_HALL }, { "luar", FAULT_TEMP_MOS },
    };
    for (int c = 0; c < 5; c++) {
        d = run; m = m_run;
        drive_in_t in;
        if (c == 0) m.vdc = 96;
        if (c == 1) m.vdc = 15;
        if (c == 3) m.force_hall = 0;
        if (c == 4) drive_trip(&d, FAULT_TEMP_MOS);
        if (c == 2) {
            plant_sample(&m, &in);
            in.cur_raw[0] = 1500; in.cur_raw[1] = 2300; in.cur_raw[2] = 2300;
            drive_step(&d, &in);
            CHECK(!d.out.gate_on);      /* mati pada siklus yang sama */
        }
        plant_run(&m, &d, 0.001);
        CHECK(d.state == ST_FAULT && (d.fault & cases[c].f));
        CHECK(!d.out.gate_on);
        CHECK(drive_start(&d, ST_SPEED, 1000) == DRV_ERR_STATE);    /* terkunci */
        m.vdc = 60; m.force_hall = -1;
        plant_run(&m, &d, 0.1);
        CHECK(d.state == ST_FAULT);
        CHECK(drive_clear(&d) == DRV_OK && d.state == ST_IDLE);
    }

    /* Rotor macet. */
    boot(&m, &d);
    calibrate(&m, &d);
    m.lock = true;
    drive_start(&d, ST_SPEED, 1000);
    plant_run(&m, &d, 6);
    CHECK(d.fault & FAULT_STALL);

    /* Hall tidak berubah selama kalibrasi: harus gagal, bukan menghasilkan tabel. */
    boot(&m, &d);
    m.force_hall = 3;
    drive_start(&d, ST_HALL_CAL, 0);
    plant_run(&m, &d, 10);
    CHECK((d.fault & FAULT_HALL_CAL) && !d.hall.calibrated);
}

static void test_open_loop(void)
{
    plant_t m; drive_t d;
    boot(&m, &d);
    CHECK(drive_start(&d, ST_OPEN_LOOP, 200) == DRV_OK);
    plant_run(&m, &d, 5);
    NEAR(plant_rpm(&m), 200, 15);
}

int main(void)
{
    test_units();
    test_interlocks();
    test_bench_limits();
    test_id_hold();
    test_open_loop();
    test_speed();
    test_field_weakening();
    test_faults();
    printf("%d pemeriksaan, %d gagal\n", g_count, g_fail);
    return g_fail ? EXIT_FAILURE : EXIT_SUCCESS;
}
