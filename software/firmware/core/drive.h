/* Mesin status pengendali. Menyatukan semua modul core, tetap tanpa hardware:
 * driver mengisi drive_in_t, memanggil drive_step() tiap periode PWM, lalu
 * menerapkan drive_out_t. */
#ifndef DRIVE_H
#define DRIVE_H

#include "current_ctrl.h"
#include "current_sense.h"
#include "field_weakening.h"
#include "hall.h"
#include "protection.h"

typedef struct {
    float r, ld, lq, lambda, pole_pairs;
    float i_max, i_low, i_ol, i_trip;
    float rpm_max, ramp, spd_kp, spd_ki;
    float fw_kv, fw_kp, fw_ki, fw_id_max, v_safe;
    float v_ov, v_uv, v_regen_start, v_regen_end;
} drive_params_t;

typedef enum {
    ST_OFFSET_CAL,  /* gate mati, mengukur offset arus */
    ST_IDLE,        /* gate mati */
    ST_PWM_TEST,    /* duty 50% pada semua fasa, untuk osiloskop */
    ST_ID_HOLD,     /* arus d konstan pada sudut tetap, uji error sensor arus */
    ST_OPEN_LOOP,   /* arus konstan dengan sudut berputar */
    ST_HALL_CAL,
    ST_SPEED,
    ST_STOPPING,    /* turun ke putaran rendah, lalu gate mati */
    ST_FAULT,       /* gate mati, terkunci sampai drive_clear() */
} drive_state_t;

typedef enum {
    DRV_OK, DRV_ERR_STATE, DRV_ERR_PARAM, DRV_ERR_HALL, DRV_ERR_MOVING,
    DRV_ERR_VDC, DRV_ERR_FW_ACTIVE, DRV_ERR_RANGE,
} drive_err_t;

typedef struct {
    uint16_t cur_raw[3];
    float vdc;
    hall_sample_t hall;
} drive_in_t;

typedef struct {
    float duty[3];
    bool gate_on;
} drive_out_t;

typedef struct {
    drive_params_t p;
    drive_state_t state;
    uint32_t fault;             /* gabungan FAULT_* */

    current_sense_t cs;
    current_ctrl_t cc;
    pi_ctrl_t spd;
    field_weakening_t fw;
    hall_t hall;
    prot_limits_t lim;

    float vdc, rpm, rpm_target, rpm_ref;
    dq_t i, i_ref, v;
    abc_t i_abc;
    float theta;                /* sudut yang dipakai kendali */
    float ol_w;                 /* kecepatan sudut open loop (rad/s listrik) */
    uint32_t precharge, slow, stall_ms;
    drive_out_t out;

    float cal_rev, cal_s[8], cal_c[8];
    uint32_t cal_n[8];
    int cal_phase;              /* 0 naik arus, 1 maju, 2 mundur */
} drive_t;

void drive_init(drive_t *d, const drive_params_t *p);
void drive_step(drive_t *d, const drive_in_t *in);      /* tiap periode PWM */

/* Perintah. Panggil dengan interupsi dimatikan. */
drive_err_t drive_set_params(drive_t *d, const drive_params_t *p);
drive_err_t drive_start(drive_t *d, drive_state_t mode, float rpm);
drive_err_t drive_set_speed(drive_t *d, float rpm);
drive_err_t drive_enable_fw(drive_t *d, bool on);
drive_err_t drive_stop(drive_t *d);     /* berhenti terkendali */
drive_err_t drive_coast(drive_t *d);    /* gate mati sekarang, untuk uji back-EMF */
drive_err_t drive_clear(drive_t *d);
void drive_trip(drive_t *d, uint32_t fault);

float drive_rpm_limit(const drive_t *d);

#endif
