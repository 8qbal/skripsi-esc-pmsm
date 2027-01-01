/* Konstanta kendali yang ditetapkan saat kompilasi. */
#ifndef CONTROL_CONFIG_H
#define CONTROL_CONFIG_H

#define PWM_HZ              20000
#define SLOW_DIV            20          /* loop kecepatan dan field weakening 1 kHz */
#define TS                  (1.0f / (float)PWM_HZ)
#define TS_SLOW             (TS * (float)SLOW_DIV)

/* Dead time TIM1. Resistor DT UCC21520 memberi ~100 ns, tetapi empat MOSFET
 * paralel dengan resistor gate 10 ohm kemungkinan mati lebih lambat. Yang berlaku
 * adalah nilai terbesar. Turunkan hanya setelah diukur dengan osiloskop. */
#define DEADTIME_NS         400

#define CURRENT_BW_RAD_S    (TWO_PI_F * 1000.0f)
#define MOD_MAX             0.95f       /* terhadap Vdc/sqrt(3); sisa waktu untuk sampling arus */
#define DUTY_MAX_VALID      0.80f       /* di atas ini arus fasa direkonstruksi */
/* Sampling di puncak counter, duty berlaku mulai setengah periode kemudian selama
 * satu periode penuh. Titik tengahnya 1,0 Ts setelah sampling. */
#define DELAY_COMP_TS       1.0f

#define HALL_INTERP_MIN_W   120.0f      /* rad/s listrik, di bawahnya pakai tengah sektor */
#define OFFSET_SAMPLES      4000u       /* 0,2 s */
#define PRECHARGE_TICKS     400u        /* 20 ms low-side menyala untuk mengisi bootstrap */
#define ID_SLEW_A_S         200.0f
#define VMAG_FILTER         0.05f
#define VDC_FILTER          0.10f
#define STOP_RPM            60.0f
#define STOP_RAMP_RPM_S     1000.0f
#define STALL_MS            2000u

/* Kalibrasi Hall: satu putaran listrik per detik, satu putaran pertama dibuang. */
#define CAL_W_E             TWO_PI_F
#define CAL_REVS            4.0f
#define OL_ACCEL_RPM_S      100.0f

#define T_MOS_MAX_C         100.0f
#define T_MOTOR_MAX_C       120.0f      /* belum ada data dari motor */

#endif
