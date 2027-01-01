/* Firmware FOC sensor Hall untuk PCB hasil revisi BESC-G2.
 * Seluruh kendali berjalan di ADC_IRQHandler, sekali tiap periode PWM.
 * Loop utama hanya menangani suhu, perintah, telemetri, dan watchdog. */
#include "adc.h"
#include "app.h"
#include "board.h"
#include "board_besc.h"
#include "control_config.h"
#include "hall_tim3.h"
#include "motor_params.h"
#include "pwm_tim1.h"
#include "temperature.h"
#include "uart3.h"

#define LATE_LIMIT 3u

drive_t g_drive;
volatile uint32_t g_ticks, g_isr_cycles_max, g_late;
float g_t_mos, g_t_motor;
static volatile uint16_t s_raw_mos, s_raw_motor;

void ADC_IRQHandler(void)
{
    static uint32_t late_run;
    uint32_t t0 = DWT->CYCCNT;
    adc_raw_t raw;
    drive_in_t in;

    adc_read(&raw);
    hall_tim_read(&in.hall);
    for (int k = 0; k < 3; k++) {
        in.cur_raw[k] = raw.cur[k];
    }
    in.vdc = (float)raw.vbus * BOARD_V_PER_COUNT;
    s_raw_mos = raw.t_mos;
    s_raw_motor = raw.t_motor;

    drive_step(&g_drive, &in);
    if (pwm_apply(g_drive.out.duty, g_drive.out.gate_on)) {
        late_run = 0;
    } else {
        g_late++;
        if (++late_run >= LATE_LIMIT) {
            drive_trip(&g_drive, FAULT_ISR_LATE);
            gate_kill();
        }
    }
    g_ticks++;

    uint32_t dt = DWT->CYCCNT - t0;
    if (dt > g_isr_cycles_max) {
        g_isr_cycles_max = dt;
    }
}

static void dead_end(void)
{
    gate_kill();
    for (;;) { }            /* watchdog me-reset, gate tetap mati */
}

void NMI_Handler(void)        { dead_end(); }
void HardFault_Handler(void)  { dead_end(); }
void MemManage_Handler(void)  { dead_end(); }
void BusFault_Handler(void)   { dead_end(); }
void UsageFault_Handler(void) { dead_end(); }

static void temperature_poll(void)
{
    g_t_mos = temp_mosfet(s_raw_mos);
    g_t_motor = temp_motor(s_raw_motor);

    __disable_irq();
    if (g_drive.out.gate_on) {
        uint32_t f = prot_temp(&g_drive.lim, g_t_mos, g_t_motor);
        if (f) {
            drive_trip(&g_drive, f);
            gate_kill();
        }
    }
    __enable_irq();
}

int main(void)
{
    board_gate_safe();
    board_gpio_init();
    if (!board_clock_init()) {
        for (;;) {          /* tanpa HSE gate tidak pernah diaktifkan */
            led_red(true);
            for (volatile uint32_t n = 0; n < 400000u; n++) { }
            led_red(false);
            for (volatile uint32_t n = 0; n < 400000u; n++) { }
        }
    }

    drive_init(&g_drive, &MOTOR_DEFAULTS);
#if HALL_TABLE_VALID
    float table[8];
    for (int k = 0; k < 8; k++) {
        table[k] = HALL_TABLE_DEG[k] * DEG_F;
    }
    hall_set_table(&g_drive.hall, table);
#else
    (void)HALL_TABLE_DEG;
#endif

    uart_init();
    cli_init();
    hall_tim_init();
    pwm_init();
    adc_init();
    NVIC_SetPriority(ADC_IRQn, 0);
    NVIC_EnableIRQ(ADC_IRQn);
    board_watchdog_start();
    pwm_start();

    uint32_t last = 0, t_temp = 0;
    for (;;) {
        uint32_t now = g_ticks;
        if (now != last) {      /* watchdog hanya diberi makan jika ISR hidup */
            last = now;
            board_watchdog_kick();
        }
        if (now - t_temp >= PWM_HZ / 20) {
            t_temp = now;
            temperature_poll();
            led_green(g_drive.out.gate_on);
            led_red(g_drive.state == ST_FAULT);
        }
        cli_poll();
    }
}
