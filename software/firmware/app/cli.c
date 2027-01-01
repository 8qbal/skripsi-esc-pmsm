/* Perintah teks dan telemetri CSV lewat UART. */
#include <string.h>
#include "app.h"
#include "board.h"
#include "control_config.h"
#include "uart3.h"

typedef struct { char b[256]; size_t n; } line_t;

static void put(line_t *l, const char *s)
{
    while (*s && l->n < sizeof l->b) {
        l->b[l->n++] = *s++;
    }
}

static void put_u(line_t *l, uint32_t x)
{
    char t[11];
    int k = 10;
    t[k] = '\0';
    do { t[--k] = (char)('0' + x % 10u); x /= 10u; } while (x);
    put(l, &t[k]);
}

static void put_f(line_t *l, float x, int dec)
{
    static const float POW[] = { 1.0f, 10.0f, 100.0f, 1e3f, 1e4f, 1e5f, 1e6f, 1e7f };
    if (!isfinite(x)) {
        put(l, "nan");
        return;
    }
    if (x < 0.0f) {
        put(l, "-");
        x = -x;
    }
    uint32_t scale = (uint32_t)POW[dec];
    uint32_t whole = (uint32_t)x;
    uint32_t frac = (uint32_t)((x - (float)whole) * POW[dec] + 0.5f);
    if (frac >= scale) {
        whole++;
        frac -= scale;
    }
    put_u(l, whole);
    if (dec > 0) {
        put(l, ".");
        for (uint32_t d = scale / 10u; d > 1u && frac < d; d /= 10u) {
            put(l, "0");
        }
        put_u(l, frac);
    }
}

static void send(line_t *l)
{
    put(l, "\r\n");
    uart_write(l->b, l->n);
}

static void say(const char *s)
{
    line_t l = { .n = 0 };
    put(&l, s);
    send(&l);
}

static bool parse_f(const char *s, float *out)
{
    float x = 0.0f, scale = 1.0f, sign = 1.0f;
    int digits = 0, exp = 0;
    bool dot = false;

    if (!s) return false;
    if (*s == '-') { sign = -1.0f; s++; }
    for (; (*s >= '0' && *s <= '9') || *s == '.'; s++) {
        if (*s == '.') {
            if (dot) return false;
            dot = true;
        } else {
            x = x * 10.0f + (float)(*s - '0');
            if (dot) scale *= 10.0f;
            digits++;
        }
    }
    if (*s == 'e' || *s == 'E') {       /* mis. 50e-6 */
        int es = 1;
        s++;
        if (*s == '-') { es = -1; s++; }
        if (*s < '0' || *s > '9') return false;
        for (; *s >= '0' && *s <= '9' && exp < 30; s++) exp = exp * 10 + (*s - '0');
        exp *= es;
    }
    if (digits == 0 || digits > 12 || *s != '\0') return false;
    x = sign * x / scale;
    for (; exp > 0; exp--) x *= 10.0f;
    for (; exp < 0; exp++) x /= 10.0f;
    *out = x;
    return true;
}

/* ---------- parameter ---------- */

#define P(name) { #name, offsetof(drive_params_t, name) }
static const struct { const char *name; size_t off; } PARAMS[] = {
    P(r), P(ld), P(lq), P(lambda), P(pole_pairs), P(i_max), P(i_low), P(i_ol), P(i_trip),
    P(rpm_max), P(ramp), P(spd_kp), P(spd_ki), P(fw_kv), P(fw_kp), P(fw_ki), P(fw_id_max),
    P(v_safe), P(v_ov), P(v_uv), P(v_regen_start), P(v_regen_end),
};
#define N_PARAMS (sizeof PARAMS / sizeof PARAMS[0])
_Static_assert(sizeof(drive_params_t) == N_PARAMS * sizeof(float), "ada parameter yang belum didaftarkan");

static const char *const STATES[] = { "offset_cal", "idle", "pwm_test", "id_hold", "open_loop",
                                      "hall_cal", "speed", "stopping", "fault" };
static const char *const ERRORS[] = {
    "ok", "ditolak: status tidak sesuai", "ditolak: parameter motor belum diisi (r ld lq pole_pairs lambda)",
    "ditolak: Hall belum dikalibrasi", "ditolak: rotor masih berputar", "ditolak: Vdc di luar batas",
    "ditolak: field weakening sedang bekerja, turunkan kecepatan dulu", "ditolak: nilai di luar rentang" };
static const char *const FAULTS[] = { "overcurrent", "overvoltage", "undervoltage", "suhu_mosfet",
    "suhu_motor", "hall", "offset_arus", "overspeed", "stall", "isr_terlambat", "kalibrasi_hall" };

static void show_params(void)
{
    for (size_t k = 0; k < N_PARAMS; k++) {
        line_t l = { .n = 0 };
        float v;
        memcpy(&v, (const char *)&g_drive.p + PARAMS[k].off, sizeof v);
        put(&l, PARAMS[k].name);
        put(&l, " ");
        put_f(&l, v, 7);
        send(&l);
    }
}

static void set_param(const char *name, const char *val)
{
    drive_params_t p = g_drive.p;
    float v;
    for (size_t k = 0; name && k < N_PARAMS; k++) {
        if (strcmp(name, PARAMS[k].name) == 0) {
            if (!parse_f(val, &v)) {
                break;
            }
            memcpy((char *)&p + PARAMS[k].off, &v, sizeof v);
            __disable_irq();
            drive_err_t e = drive_set_params(&g_drive, &p);
            __enable_irq();
            say(ERRORS[e]);
            return;
        }
    }
    say("pakai: set <nama> <nilai>, lihat 'params'");
}

static void show_status(void)
{
    line_t l = { .n = 0 };
    put(&l, "status "); put(&l, STATES[g_drive.state]);
    put(&l, " | fault");
    if (!g_drive.fault) put(&l, " -");
    for (unsigned k = 0; k < sizeof FAULTS / sizeof FAULTS[0]; k++) {
        if (g_drive.fault & (1u << k)) { put(&l, " "); put(&l, FAULTS[k]); }
    }
    put(&l, " | Vdc "); put_f(&l, g_drive.vdc, 2);
    put(&l, " | Tmos "); put_f(&l, g_t_mos, 1);
    put(&l, " | Tmotor "); put_f(&l, g_t_motor, 1);
    send(&l);

    l.n = 0;
    put(&l, "hall "); put_u(&l, g_drive.hall.cur);
    put(&l, g_drive.hall.calibrated ? " terkalibrasi" : " BELUM dikalibrasi");
    put(&l, " | transisi "); put_u(&l, g_drive.hall.edges);
    put(&l, " | batas rpm "); put_f(&l, drive_rpm_limit(&g_drive), 0);
    put(&l, " | fw "); put(&l, g_drive.fw.enabled ? "on" : "off");
    put(&l, " | isr_maks_us "); put_f(&l, (float)g_isr_cycles_max / 168.0f, 1);
    put(&l, " | terlambat "); put_u(&l, g_late);
    send(&l);

    l.n = 0;
    put(&l, "offset adc");
    for (int k = 0; k < 3; k++) { put(&l, " "); put_f(&l, g_drive.cs.offset[k], 1); }
    send(&l);
}

static void show_hall(void)
{
    line_t l = { .n = 0 };
    if (!g_drive.hall.calibrated) {
        say("Hall belum dikalibrasi, jalankan 'cal'");
        return;
    }
    put(&l, "HALL_TABLE_DEG = { 0");
    for (int k = 1; k <= 6; k++) {
        put(&l, ", ");
        put_f(&l, g_drive.hall.center[k] / DEG_F, 1);
        put(&l, "f");
    }
    put(&l, ", 0 }");
    send(&l);
}

/* ---------- telemetri ---------- */

static uint32_t s_log_div, s_log_t;

static void log_start(float hz)
{
    s_log_div = hz >= 1.0f ? (uint32_t)((float)PWM_HZ / fminf(hz, 400.0f)) : 0u;
    s_log_t = g_ticks;
    if (s_log_div) {
        say("t_ms,status,fault,rpm,rpm_ref,vdc,id,iq,vd,vq,id_ref,iq_ref,theta,transisi");
    }
}

static void log_poll(void)
{
    uint32_t now = g_ticks;
    if (!s_log_div || now - s_log_t < s_log_div) {
        return;
    }
    s_log_t += s_log_div;

    __disable_irq();
    const float v[] = { g_drive.rpm, g_drive.rpm_ref, g_drive.vdc, g_drive.i.d, g_drive.i.q,
                        g_drive.v.d, g_drive.v.q, g_drive.i_ref.d, g_drive.i_ref.q, g_drive.theta };
    uint32_t st = g_drive.state, fault = g_drive.fault, edges = g_drive.hall.edges;
    __enable_irq();

    line_t l = { .n = 0 };
    put_u(&l, now / (PWM_HZ / 1000)); put(&l, ",");
    put_u(&l, st); put(&l, ",");
    put_u(&l, fault);
    for (size_t k = 0; k < sizeof v / sizeof v[0]; k++) {
        put(&l, ",");
        put_f(&l, v[k], k < 2 ? 1 : 2);
    }
    put(&l, ","); put_u(&l, edges);
    send(&l);
}

/* ---------- perintah ---------- */

static void help(void)
{
    say("status | params | set <nama> <nilai> | hall | log <hz, 0=mati>");
    say("pwm            duty 50% semua fasa (cek osiloskop)");
    say("idhold         arus d = i_ol pada sudut tetap");
    say("ol <rpm>       open loop dengan arus i_ol");
    say("cal            kalibrasi Hall, rotor harus bebas berputar");
    say("run <rpm>      kendali kecepatan; 'speed <rpm>' mengubah acuan");
    say("fw on|off      field weakening, hanya saat run");
    say("stop           turun lalu gate mati | coast: gate mati sekarang");
    say("clear          hapus fault");
}

/* Ambil satu kata dan majukan *s. NULL jika habis. */
static char *word(char **s)
{
    char *p = *s;
    while (*p == ' ') p++;
    if (!*p) return NULL;
    char *start = p;
    while (*p && *p != ' ') p++;
    if (*p) *p++ = '\0';
    *s = p;
    return start;
}

static void execute(char *s)
{
    char *cmd = word(&s), *a = word(&s), *b = word(&s);
    float x = 0.0f;
    drive_err_t e;

    if (!cmd) return;
    if (!strcmp(cmd, "help"))   { help(); return; }
    if (!strcmp(cmd, "status")) { show_status(); return; }
    if (!strcmp(cmd, "params")) { show_params(); return; }
    if (!strcmp(cmd, "hall"))   { show_hall(); return; }
    if (!strcmp(cmd, "set"))    { set_param(a, b); return; }

    bool needs_arg = !strcmp(cmd, "log") || !strcmp(cmd, "ol") || !strcmp(cmd, "run") || !strcmp(cmd, "speed");
    if (needs_arg && !parse_f(a, &x)) {
        say("butuh angka");
        return;
    }
    if (!strcmp(cmd, "log"))    { log_start(x); return; }

    bool on = a && !strcmp(a, "on"), off = a && !strcmp(a, "off");
    __disable_irq();
    if (!strcmp(cmd, "pwm"))         e = drive_start(&g_drive, ST_PWM_TEST, 0.0f);
    else if (!strcmp(cmd, "idhold")) e = drive_start(&g_drive, ST_ID_HOLD, 0.0f);
    else if (!strcmp(cmd, "ol"))     e = drive_start(&g_drive, ST_OPEN_LOOP, x);
    else if (!strcmp(cmd, "cal"))    e = drive_start(&g_drive, ST_HALL_CAL, 0.0f);
    else if (!strcmp(cmd, "run"))    e = drive_start(&g_drive, ST_SPEED, x);
    else if (!strcmp(cmd, "speed"))  e = drive_set_speed(&g_drive, x);
    else if (!strcmp(cmd, "fw") && (on || off)) e = drive_enable_fw(&g_drive, on);
    else if (!strcmp(cmd, "stop"))   e = drive_stop(&g_drive);
    else if (!strcmp(cmd, "coast"))  e = drive_coast(&g_drive);
    else if (!strcmp(cmd, "clear"))  e = drive_clear(&g_drive);
    else {
        __enable_irq();
        say("perintah tidak dikenal, ketik 'help'");
        return;
    }
    if (!g_drive.out.gate_on) {
        gate_kill();        /* jangan menunggu ISR berikutnya */
    }
    __enable_irq();
    say(ERRORS[e]);
}

void cli_init(void)
{
    uint32_t csr = RCC->CSR;
    say("");
    say("BESC FOC siap. Ketik 'help'.");
    if (csr & RCC_CSR_IWDGRSTF) {
        say("PERINGATAN: reset terakhir disebabkan watchdog");
    }
    RCC->CSR |= RCC_CSR_RMVF;
}

void cli_poll(void)
{
    static char buf[64];
    static size_t n;
    int c;

    while ((c = uart_getc()) >= 0) {
        if (c == '\r' || c == '\n') {
            buf[n] = '\0';
            if (n) execute(buf);
            n = 0;
        } else if (n < sizeof buf - 1) {
            buf[n++] = (char)c;
        } else {
            n = 0;          /* baris terlalu panjang dibuang */
        }
    }
    log_poll();
}
