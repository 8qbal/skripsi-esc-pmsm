#include "plant.h"
#include "board_besc.h"
#include "control_config.h"

/* Urutan Hall sengaja acak untuk menguji kalibrasi. */
static const uint8_t ORDER[6] = { 5, 1, 3, 2, 6, 4 };

static uint8_t hall_of(const plant_t *m)
{
    double a = fmod(m->th_e - m->hall_offset, 2 * M_PI);
    if (a < 0) a += 2 * M_PI;
    return ORDER[(int)(a / (M_PI / 3)) % 6];
}

void plant_init(plant_t *m)
{
    *m = (plant_t){ .r = 0.010, .ld = 60e-6, .lq = 90e-6, .lambda = 0.012, .p = 5,
                    .j = 2e-3, .b = 1e-4, .tc = 0.05, .vdc = 60, .hall_offset = 0.3,
                    .force_hall = -1, .overflow = true };
    m->hall = hall_of(m);
}

double plant_rpm(const plant_t *m) { return m->w_m * 60 / (2 * M_PI); }

static uint16_t adc(double i)
{
    double x = 2047.5 + i * (double)(BOARD_SHUNT_OHM * BOARD_INA_GAIN) / 3.3 * 4095.0;
    return (uint16_t)fmin(fmax(x + 0.5, 0), 4095);
}

static bool s_edge; static double s_interval;

void plant_sample(plant_t *m, drive_in_t *in)
{
    double c = cos(m->th_e), s = sin(m->th_e);
    double al = m->id * c - m->iq * s, be = m->id * s + m->iq * c;
    double i[3] = { al, -al / 2 + be * sqrt(3) / 2, -al / 2 - be * sqrt(3) / 2 };
    for (int k = 0; k < 3; k++) {
        /* Fasa dengan low-side terlalu singkat memberi pembacaan rusak. */
        in->cur_raw[k] = m->gate && m->duty[k] > 0.93f ? 2047 : adc(i[k]);
        m->i_peak = fmax(m->i_peak, fabs(i[k]));
    }
    in->vdc = (float)m->vdc;
    in->hall = (hall_sample_t){
        .state = m->force_hall >= 0 ? (uint8_t)m->force_hall : m->hall,
        .edge = s_edge, .interval_us = (uint16_t)fmod(s_interval, 65536),
        .elapsed_us = (uint16_t)fmod(m->since_us, 65536), .timeout = m->overflow };
    s_edge = false;
    m->overflow = false;
}

static void integrate(plant_t *m, double t)
{
    const int n = 10;
    double h = t / n;
    for (int k = 0; k < n; k++) {
        double we = m->w_m * m->p;
        if (m->gate) {
            double a = (double)m->duty[0], b = (double)m->duty[1], c = (double)m->duty[2];
            double al = m->vdc * (2 * a - b - c) / 3, be = m->vdc * (b - c) / sqrt(3);
            double co = cos(m->th_e), si = sin(m->th_e);
            double vd = al * co + be * si, vq = -al * si + be * co;
            double did = (vd - m->r * m->id + we * m->lq * m->iq) / m->ld;
            double diq = (vq - m->r * m->iq - we * (m->ld * m->id + m->lambda)) / m->lq;
            m->id += did * h;
            m->iq += diq * h;
        } else {
            m->id = m->iq = 0;
        }
        double te = 1.5 * m->p * (m->lambda * m->iq + (m->ld - m->lq) * m->id * m->iq);
        double fr = m->b * m->w_m;
        double net = te - fr;
        if (fabs(m->w_m) < 0.05 && fabs(net) < m->tc) { m->w_m = 0; net = 0; }
        else net -= m->tc * (m->w_m != 0 ? copysign(1, m->w_m) : copysign(1, net));
        if (m->lock) m->w_m = 0; else m->w_m += net / m->j * h;
        m->th_e = fmod(m->th_e + m->w_m * m->p * h, 2 * M_PI);

        double before = m->since_us;
        m->since_us += h * 1e6;
        if (floor(m->since_us / 65536) > floor(before / 65536)) m->overflow = true;
        uint8_t now = hall_of(m);
        if (now != m->hall) {
            s_interval = m->since_us; s_edge = true;
            m->since_us = 0; m->hall = now;
        }
    }
}

void plant_advance(plant_t *m, const drive_out_t *out)
{
    integrate(m, 0.5 * (double)TS);     /* duty lama masih berlaku setengah periode */
    for (int k = 0; k < 3; k++) m->duty[k] = out->duty[k];
    m->gate = out->gate_on;
    integrate(m, 0.5 * (double)TS);
}

void plant_run(plant_t *m, drive_t *d, double seconds)
{
    drive_in_t in;
    for (long n = lround(seconds * PWM_HZ); n > 0; n--) {
        plant_sample(m, &in);
        drive_step(d, &in);
        plant_advance(m, &d->out);
    }
}
