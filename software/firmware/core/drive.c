#include "drive.h"
#include "svpwm.h"
#include "../config/board_besc.h"
#include "../config/control_config.h"

/* ---------- bantuan ---------- */

static void outputs_off(drive_t *d)
{
    d->out = (drive_out_t){ .gate_on = false };
}

static void control_reset(drive_t *d)
{
    current_ctrl_reset(&d->cc);
    pi_reset(&d->spd);
    fw_reset(&d->fw);
    d->i_ref = (dq_t){ 0 };
    d->v = (dq_t){ 0 };
    d->rpm_ref = 0.0f;
    d->ol_w = 0.0f;
    d->theta = 0.0f;
    d->stall_ms = 0;
}

static void go_idle(drive_t *d)
{
    outputs_off(d);
    control_reset(d);
    d->rpm_target = 0.0f;
    d->fw.enabled = false;
    d->state = ST_IDLE;
}

static bool gate_state(drive_state_t s)
{
    return s >= ST_PWM_TEST && s <= ST_STOPPING;
}

static bool have_current_params(const drive_params_t *p)
{
    return p->r > 0.0f && p->ld > 0.0f && p->lq > 0.0f;
}

static float rpm_to_we(const drive_t *d, float rpm)
{
    return rpm * d->p.pole_pairs * TWO_PI_F / 60.0f;
}

static float we_to_rpm(const drive_t *d, float w)
{
    return d->p.pole_pairs > 0.0f ? w * 60.0f / (TWO_PI_F * d->p.pole_pairs) : 0.0f;
}

/* Batas kecepatan acuan: putaran motor dan back-EMF aman untuk DC-link. */
float drive_rpm_limit(const drive_t *d)
{
    float lim = d->p.rpm_max;
    if (d->p.lambda > 0.0f && d->p.pole_pairs > 0.0f) {
        lim = fminf(lim, we_to_rpm(d, fw_speed_limit(d->p.v_safe, d->p.lambda)));
    }
    return lim;
}

/* ---------- perintah ---------- */

static void apply_params(drive_t *d, const drive_params_t *p)
{
    d->p = *p;
    current_ctrl_tune(&d->cc, p->r, p->ld, p->lq, CURRENT_BW_RAD_S);
    d->spd.kp = p->spd_kp;
    d->spd.ki = p->spd_ki;
    d->fw.pi.kp = p->fw_kp;
    d->fw.pi.ki = p->fw_ki;
    d->fw.k_v = p->fw_kv;
    d->fw.id_max = p->fw_id_max;
    d->lim = (prot_limits_t){
        .i_trip = p->i_trip, .v_ov = p->v_ov, .v_uv = p->v_uv,
        .t_mos_max = T_MOS_MAX_C, .t_motor_max = T_MOTOR_MAX_C,
    };
}

static bool in_range(float x, float lo, float hi)
{
    return x >= lo && x <= hi;      /* false untuk NaN */
}

static bool params_ok(const drive_params_t *p)
{
    return in_range(p->r, 0.0f, 1.0f) && in_range(p->ld, 0.0f, 0.01f)
        && in_range(p->lq, 0.0f, 0.01f) && in_range(p->lambda, 0.0f, 1.0f)
        && in_range(p->pole_pairs, 0.0f, 50.0f) && floorf(p->pole_pairs) == p->pole_pairs
        && in_range(p->i_trip, 1.0f, 200.0f)
        && in_range(p->i_max, 0.0f, 0.8f * p->i_trip)
        && in_range(p->i_low, 0.0f, p->i_max) && in_range(p->i_ol, 0.0f, p->i_max)
        && in_range(p->rpm_max, 0.0f, 7000.0f) && in_range(p->ramp, 0.0f, 1e6f)
        && in_range(p->spd_kp, 0.0f, 10.0f) && in_range(p->spd_ki, 0.0f, 100.0f)
        && in_range(p->fw_kv, 0.5f, MOD_MAX - 0.02f)
        && in_range(p->fw_kp, 0.0f, 50.0f) && in_range(p->fw_ki, 0.0f, 5000.0f)
        && in_range(p->fw_id_max, 0.0f, 0.9f * p->i_max)
        && in_range(p->v_ov, 1.0f, 98.0f) && in_range(p->v_safe, 1.0f, p->v_ov)
        && in_range(p->v_uv, 5.0f, p->v_ov)
        && in_range(p->v_regen_end, 1.0f, p->v_ov)
        && in_range(p->v_regen_start, 0.0f, p->v_regen_end - 0.5f);
}

drive_err_t drive_set_params(drive_t *d, const drive_params_t *p)
{
    if (d->state != ST_IDLE) {
        return DRV_ERR_STATE;
    }
    if (!params_ok(p)) {
        return DRV_ERR_RANGE;
    }
    apply_params(d, p);
    return DRV_OK;
}

void drive_init(drive_t *d, const drive_params_t *p)
{
    *d = (drive_t){ .state = ST_OFFSET_CAL };
    current_sense_init(&d->cs, BOARD_AMP_PER_COUNT);
    hall_init(&d->hall, HALL_INTERP_MIN_W);
    apply_params(d, p);
}

drive_err_t drive_start(drive_t *d, drive_state_t mode, float rpm)
{
    if (d->state != ST_IDLE || mode < ST_PWM_TEST || mode > ST_SPEED) {
        return DRV_ERR_STATE;
    }
    if (!(d->vdc > d->p.v_uv && d->vdc < d->p.v_ov)) {
        return DRV_ERR_VDC;
    }
    /* Menyalakan gate saat rotor berputar akan menghubung-singkat back-EMF. */
    if (d->hall.moving) {
        return DRV_ERR_MOVING;
    }
    if (mode != ST_PWM_TEST && !have_current_params(&d->p)) {
        return DRV_ERR_PARAM;
    }
    if ((mode == ST_OPEN_LOOP || mode == ST_SPEED) && !(d->p.pole_pairs > 0.0f)) {
        return DRV_ERR_PARAM;
    }
    if (mode == ST_SPEED && !d->hall.calibrated) {
        return DRV_ERR_HALL;
    }
    if (!isfinite(rpm)) {
        return DRV_ERR_RANGE;
    }
    control_reset(d);
    hall_clear_error(&d->hall);
    float lim = drive_rpm_limit(d);
    d->rpm_target = clampf(rpm, -lim, lim);
    d->precharge = PRECHARGE_TICKS;
    d->cal_phase = 0;
    d->cal_rev = 0.0f;
    for (int k = 0; k < 8; k++) {
        d->cal_s[k] = d->cal_c[k] = 0.0f;
        d->cal_n[k] = 0;
    }
    d->state = mode;
    return DRV_OK;
}

drive_err_t drive_set_speed(drive_t *d, float rpm)
{
    if (d->state != ST_SPEED && d->state != ST_OPEN_LOOP) {
        return DRV_ERR_STATE;
    }
    if (!isfinite(rpm)) {
        return DRV_ERR_RANGE;
    }
    float lim = drive_rpm_limit(d);
    d->rpm_target = clampf(rpm, -lim, lim);
    return DRV_OK;
}

drive_err_t drive_enable_fw(drive_t *d, bool on)
{
    if (!on) {
        /* Di atas base speed, mematikan FW akan menghilangkan kendali arus. */
        if (d->fw.id_ref < -0.1f) {
            return DRV_ERR_FW_ACTIVE;
        }
        d->fw.enabled = false;
        return DRV_OK;
    }
    if (d->state != ST_SPEED) {
        return DRV_ERR_STATE;
    }
    if (!(d->p.lambda > 0.0f)) {
        return DRV_ERR_PARAM;
    }
    d->fw.enabled = true;
    return DRV_OK;
}

drive_err_t drive_stop(drive_t *d)
{
    if (d->state == ST_SPEED) {
        d->rpm_target = 0.0f;
        d->state = ST_STOPPING;
    } else if (gate_state(d->state) && d->state != ST_STOPPING) {
        go_idle(d);
    }
    return DRV_OK;
}

drive_err_t drive_coast(drive_t *d)
{
    if (d->fw.id_ref < -0.1f) {
        return DRV_ERR_FW_ACTIVE;
    }
    if (!gate_state(d->state)) {
        return DRV_ERR_STATE;
    }
    go_idle(d);
    return DRV_OK;
}

void drive_trip(drive_t *d, uint32_t fault)
{
    if (fault == 0) {
        return;
    }
    if (d->state != ST_FAULT) {
        go_idle(d);
        d->state = ST_FAULT;
    }
    d->fault |= fault;
}

drive_err_t drive_clear(drive_t *d)
{
    if (d->state != ST_FAULT) {
        return DRV_ERR_STATE;
    }
    d->fault = 0;
    hall_clear_error(&d->hall);
    if (current_sense_offset_ok(&d->cs, BOARD_OFFSET_MID, BOARD_OFFSET_TOL)) {
        d->state = ST_IDLE;
    } else {
        current_sense_init(&d->cs, BOARD_AMP_PER_COUNT);
        d->state = ST_OFFSET_CAL;
    }
    return DRV_OK;
}

/* ---------- kalibrasi Hall ---------- */

static void hall_cal_finish(drive_t *d)
{
    float table[8] = { 0 };
    bool ok = true;

    for (int k = 1; k <= 6; k++) {
        ok = ok && d->cal_n[k] > 1000;
        table[k] = atan2f(d->cal_s[k], d->cal_c[k]);
    }
    ok = ok && hall_set_table(&d->hall, table);
    go_idle(d);
    if (!ok) {
        drive_trip(d, FAULT_HALL_CAL);
    }
}

static void hall_cal_step(drive_t *d)
{
    d->i_ref.d = slewf(d->i_ref.d, d->p.i_ol, d->p.i_ol * TS);      /* naik 1 detik */
    d->i_ref.q = 0.0f;
    if (d->cal_phase == 0) {
        if (d->i_ref.d >= d->p.i_ol) {
            d->cal_phase = 1;
        }
        return;
    }

    float w = d->cal_phase == 1 ? CAL_W_E : -CAL_W_E;
    d->ol_w = w;
    d->theta = wrap_pi(d->theta + w * TS);
    d->cal_rev += CAL_W_E * TS / TWO_PI_F;

    /* Rata-rata arah maju dan mundur menghapus lag rotor akibat gesekan. */
    if (d->cal_rev > 1.0f) {
        sincos_t t = fast_sincos(d->theta);
        uint8_t h = d->hall.cur;
        d->cal_s[h] += t.s;
        d->cal_c[h] += t.c;
        d->cal_n[h]++;
    }
    if (d->cal_rev >= CAL_REVS) {
        d->cal_rev = 0.0f;
        if (d->cal_phase++ == 2) {
            hall_cal_finish(d);
        }
    }
}

/* ---------- loop kecepatan 1 kHz ---------- */

static void speed_loop(drive_t *d)
{
    bool stopping = d->state == ST_STOPPING;
    float ramp = d->p.ramp;

    if (stopping) {
        ramp = ramp > 0.0f ? fminf(ramp, STOP_RAMP_RPM_S) : STOP_RAMP_RPM_S;
    }
    d->rpm_ref = ramp > 0.0f ? slewf(d->rpm_ref, d->rpm_target, ramp * TS_SLOW)
                             : d->rpm_target;

    d->i_ref.d = fw_run(&d->fw, d->vdc, ID_SLEW_A_S, TS_SLOW);

    float lim = fw_iq_limit(d->p.i_max, d->i_ref.d);
    if (!d->hall.interpolating) {
        lim = fminf(lim, d->p.i_low);
    }

    /* Kurangi arus pengereman saat bus naik. */
    float brake = lim * clampf((d->p.v_regen_end - d->vdc)
                               / (d->p.v_regen_end - d->p.v_regen_start), 0.0f, 1.0f);
    float hi = d->rpm < 0.0f ? brake : lim;
    float lo = d->rpm > 0.0f ? -brake : -lim;
    d->i_ref.q = pi_run(&d->spd, d->rpm_ref - d->rpm, TS_SLOW, lo, hi);

    if (stopping && fabsf(d->rpm_ref) < 1.0f && fabsf(d->rpm) < STOP_RPM) {
        go_idle(d);
        return;
    }

    /* Arus penuh tanpa transisi Hall berarti rotor macet atau tabel Hall salah. */
    if (!d->hall.moving && fabsf(d->i_ref.q) >= 0.95f * lim) {
        if (++d->stall_ms > STALL_MS) {
            drive_trip(d, FAULT_STALL);
        }
    } else {
        d->stall_ms = 0;
    }
}

/* ---------- langkah tiap periode PWM ---------- */

static void current_loop(drive_t *d, float w)
{
    sincos_t t = fast_sincos(d->theta);
    d->i = park(clarke(d->i_abc), t);

    float v_max = MOD_MAX * d->vdc / SQRT3_F;
    d->v = current_ctrl_run(&d->cc, d->i_ref, d->i, v_max, TS);
    fw_filter_voltage(&d->fw, d->v, VMAG_FILTER);

    sincos_t t_out = fast_sincos(d->theta + w * DELAY_COMP_TS * TS);
    svpwm(inv_park(d->v, t_out), d->vdc, d->out.duty);
}

void drive_step(drive_t *d, const drive_in_t *in)
{
    d->vdc = d->vdc > 0.0f ? d->vdc + VDC_FILTER * (in->vdc - d->vdc) : in->vdc;
    hall_update(&d->hall, &in->hall);
    d->rpm = we_to_rpm(d, d->hall.w_e);

    if (d->state == ST_OFFSET_CAL) {
        if (current_sense_calibrate(&d->cs, in->cur_raw, OFFSET_SAMPLES)) {
            d->state = ST_IDLE;
            if (!current_sense_offset_ok(&d->cs, BOARD_OFFSET_MID, BOARD_OFFSET_TOL)) {
                drive_trip(d, FAULT_OFFSET);
            }
        }
        return;
    }

    d->i_abc = current_sense_read(&d->cs, in->cur_raw, d->out.duty, DUTY_MAX_VALID);
    if (!gate_state(d->state)) {
        d->i = (dq_t){ 0 };
        return;
    }

    /* Proteksi memakai tegangan mentah supaya tidak terlambat oleh filter. */
    uint32_t f = prot_fast(&d->lim, d->i_abc, in->vdc);
    if (d->state == ST_SPEED || d->state == ST_STOPPING || d->state == ST_HALL_CAL) {
        f |= d->hall.error ? FAULT_HALL : 0u;
    }
    if ((d->state == ST_SPEED || d->state == ST_STOPPING)
        && fabsf(d->rpm) > 1.05f * drive_rpm_limit(d)) {
        f |= FAULT_OVERSPEED;
    }
    if (f) {
        drive_trip(d, f);
        return;
    }

    d->out.gate_on = true;
    if (d->precharge > 0) {
        d->precharge--;
        d->out.duty[0] = d->out.duty[1] = d->out.duty[2] = 0.0f;
        return;
    }

    bool slow = ++d->slow >= SLOW_DIV;
    if (slow) {
        d->slow = 0;
    }

    switch (d->state) {
    case ST_PWM_TEST:
        d->out.duty[0] = d->out.duty[1] = d->out.duty[2] = 0.5f;
        return;
    case ST_ID_HOLD:
        d->i_ref.d = slewf(d->i_ref.d, d->p.i_ol, d->p.i_ol * TS);
        break;
    case ST_OPEN_LOOP:
        d->i_ref.d = slewf(d->i_ref.d, d->p.i_ol, d->p.i_ol * TS);
        if (d->i_ref.d >= d->p.i_ol) {
            d->rpm_ref = slewf(d->rpm_ref, d->rpm_target, OL_ACCEL_RPM_S * TS);
        }
        d->ol_w = rpm_to_we(d, d->rpm_ref);
        d->theta = wrap_pi(d->theta + d->ol_w * TS);
        break;
    case ST_HALL_CAL:
        hall_cal_step(d);
        break;
    default:
        d->theta = d->hall.theta;
        if (slow) {
            speed_loop(d);
        }
        break;
    }
    if (!gate_state(d->state)) {
        return;     /* selesai atau fault di dalam langkah ini */
    }
    current_loop(d, d->state >= ST_SPEED ? d->hall.w_e : d->ol_w);
}
