/* Papan: PCB hasil revisi BESC-G2. Sumber nilai: hardware/design/BESC.net. */
#ifndef BOARD_BESC_H
#define BOARD_BESC_H

#define BOARD_HSE_HZ        8000000u    /* Y3 osilator aktif, jadi HSE bypass */
#define BOARD_SYSCLK_HZ     168000000u

#define BOARD_V_REF         3.3f
#define BOARD_ADC_FULL      4095.0f

/* Shunt low-side 0,2 mOhm, INA240A1 gain 20. Pin IN+ di source MOSFET, sehingga
 * arus menuju motor menurunkan keluaran ADC (tanda negatif). */
#define BOARD_SHUNT_OHM     0.0002f
#define BOARD_INA_GAIN      (-20.0f)
#define BOARD_AMP_PER_COUNT (BOARD_V_REF / BOARD_ADC_FULL / (BOARD_SHUNT_OHM * BOARD_INA_GAIN))
#define BOARD_OFFSET_MID    2047.5f     /* REF1 = VS, REF2 = GND */
#define BOARD_OFFSET_TOL    100.0f

/* Pembagi tegangan bus 150k / 3k24 (R22, R23). */
#define BOARD_V_PER_COUNT   (BOARD_V_REF / BOARD_ADC_FULL * (150000.0f + 3240.0f) / 3240.0f)

/* NTC MOSFET: TH1 ke 3V3, R21 10k ke GND. */
#define BOARD_NTC_R25       10000.0f
#define BOARD_NTC_BETA      3380.0f
#define BOARD_NTC_PULL      10000.0f
/* Sensor suhu motor: R93 10k ke 3V3, sensor ke GND. */
#define BOARD_TMOT_PULL     10000.0f

/* Sensor suhu motor belum dipastikan pada unit (naskah: KTY, dokumen BESC: NTC).
 * Ukur resistansi pin suhu ke GND pada suhu ruang: ~1k = KTY83, ~10k = NTC. */
#define TMOT_NONE           0
#define TMOT_KTY83          1
#define TMOT_NTC10K         2
#define BOARD_TMOT_TYPE     TMOT_NONE

#endif
