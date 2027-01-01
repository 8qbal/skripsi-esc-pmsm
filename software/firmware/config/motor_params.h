/* Parameter QS Motor 165 V1 5 kW dan batas operasi.
 * Nilai 0 berarti BELUM DIUKUR. Firmware menolak mode yang membutuhkannya.
 * Semua nilai dapat diubah lewat UART ("set <nama> <nilai>") tanpa kompilasi ulang,
 * tetapi kembali ke nilai di sini setelah reset. */
#ifndef MOTOR_PARAMS_H
#define MOTOR_PARAMS_H

#include "drive.h"

static const drive_params_t MOTOR_DEFAULTS = {
    .r = 0.0f,              /* ohm, per fasa */
    .ld = 0.0f,             /* henry, per fasa */
    .lq = 0.0f,
    .lambda = 0.0f,         /* weber, dari uji back-EMF */
    .pole_pairs = 0.0f,

    /* Batas bring-up, bukan batas rancangan 5 kW. */
    .i_max = 10.0f,         /* A puncak */
    .i_low = 5.0f,          /* saat sudut masih tengah sektor Hall */
    .i_ol = 5.0f,           /* arus open loop, kalibrasi Hall, dan uji arus d */
    .i_trip = 40.0f,

    .rpm_max = 7000.0f,     /* halaman produk */
    .ramp = 2000.0f,        /* rpm/s, 0 = step */
    .spd_kp = 0.005f,       /* A/rpm */
    .spd_ki = 0.01f,        /* A/(rpm s) */

    .fw_kv = 0.90f,         /* harus di bawah MOD_MAX */
    .fw_kp = 0.2f,          /* A/V */
    .fw_ki = 50.0f,         /* A/(V s) */
    .fw_id_max = 5.0f,
    .v_safe = 90.0f,        /* batas back-EMF puncak antar-fasa, kapasitor 100 V */

    .v_ov = 95.0f,
    .v_uv = 20.0f,
    .v_regen_start = 88.0f, /* arus pengereman dikurangi mulai dari sini ... */
    .v_regen_end = 92.0f,   /* ... sampai nol di sini */
};

/* Salin keluaran perintah "hall" ke sini setelah kalibrasi, lalu set HALL_TABLE_VALID 1. */
#define HALL_TABLE_VALID 0
static const float HALL_TABLE_DEG[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };

#endif
