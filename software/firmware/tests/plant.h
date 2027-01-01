/* Model motor dq dan inverter rata-rata, hanya untuk uji unit loop tertutup.
 * Parameternya karangan, BUKAN data QS165. */
#ifndef PLANT_H
#define PLANT_H
#include "drive.h"

typedef struct {
    double r, ld, lq, lambda, p, j, b, tc;
    double id, iq, w_m, th_e, vdc;
    double hall_offset;     /* pergeseran sensor (rad) */
    float duty[3];
    bool gate;
    bool lock;              /* rotor dikunci */
    int force_hall;         /* >= 0: paksa kombinasi Hall */
    uint8_t hall; double since_us; bool overflow;
    double i_peak;
} plant_t;

void plant_init(plant_t *m);
void plant_sample(plant_t *m, drive_in_t *in);
void plant_advance(plant_t *m, const drive_out_t *out);  /* satu periode PWM */
void plant_run(plant_t *m, drive_t *d, double seconds);
double plant_rpm(const plant_t *m);
#endif
