#include "pwm_tim1.h"
#include "board.h"
#include "board_besc.h"
#include "control_config.h"

#define ARR_TICKS   (BOARD_SYSCLK_HZ / (2u * (unsigned)PWM_HZ))
#define DT_TICKS    ((unsigned)DEADTIME_NS * (BOARD_SYSCLK_HZ / 1000000u) / 1000u)
/* ADC dipicu sedikit sebelum puncak agar jendela sampling (15 siklus, 0,7 us)
 * berpusat di tengah waktu hidup low-side. */
#define TRIG_LEAD   60u

_Static_assert(DT_TICKS > 0u && DT_TICKS < 128u, "DTG hanya dipakai pada rentang linier pertama");

void pwm_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    (void)RCC->APB2ENR;

    TIM1->CR1 = TIM_CR1_CMS_0 | TIM_CR1_ARPE;
    TIM1->PSC = 0;
    TIM1->ARR = ARR_TICKS;
    TIM1->RCR = 0;      /* duty dimuat di puncak dan dasar; ISR selesai sebelum dasar */

    /* CH1-3 mode PWM 1: high-side menyala saat CNT < CCR, low-side di sekitar puncak. */
    TIM1->CCMR1 = (6u << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE
                | (6u << TIM_CCMR1_OC2M_Pos) | TIM_CCMR1_OC2PE;
    /* CH4 mode PWM 2: OC4REF naik sekali per periode, menjelang puncak. */
    TIM1->CCMR2 = (6u << TIM_CCMR2_OC3M_Pos) | TIM_CCMR2_OC3PE
                | (7u << TIM_CCMR2_OC4M_Pos) | TIM_CCMR2_OC4PE;
    TIM1->CCR1 = TIM1->CCR2 = TIM1->CCR3 = 0;
    TIM1->CCR4 = ARR_TICKS - TRIG_LEAD;
    TIM1->CR2 = TIM_CR2_MMS_2 | TIM_CR2_MMS_1 | TIM_CR2_MMS_0;      /* TRGO = OC4REF */
    TIM1->CCER = TIM_CCER_CC1E | TIM_CCER_CC1NE | TIM_CCER_CC2E | TIM_CCER_CC2NE
               | TIM_CCER_CC3E | TIM_CCER_CC3NE;
    /* OSSI/OSSR: saat MOE mati, keenam keluaran tetap ditarik rendah. */
    TIM1->BDTR = DT_TICKS | TIM_BDTR_OSSI | TIM_BDTR_OSSR;
    TIM1->EGR = TIM_EGR_UG;
    DBGMCU->APB2FZ |= DBGMCU_APB2_FZ_DBG_TIM1_STOP;

    for (unsigned pin = 8; pin <= 10; pin++) {
        gpio_af(GPIOA, pin, 1);
    }
    for (unsigned pin = 13; pin <= 15; pin++) {
        gpio_af(GPIOB, pin, 1);
    }
}

void pwm_start(void)
{
    TIM1->CR1 |= TIM_CR1_CEN;
}

bool pwm_apply(const float duty[3], bool gate_on)
{
    if (!gate_on) {
        gate_kill();
        TIM1->CCR1 = TIM1->CCR2 = TIM1->CCR3 = 0;
        return true;
    }
    /* Tahan update supaya ketiga duty dimuat bersamaan. */
    TIM1->CR1 |= TIM_CR1_UDIS;
    TIM1->CCR1 = (uint32_t)(duty[0] * (float)ARR_TICKS + 0.5f);
    TIM1->CCR2 = (uint32_t)(duty[1] * (float)ARR_TICKS + 0.5f);
    TIM1->CCR3 = (uint32_t)(duty[2] * (float)ARR_TICKS + 0.5f);
    TIM1->CR1 &= ~TIM_CR1_UDIS;
    bool in_time = (TIM1->CR1 & TIM_CR1_DIR) != 0u;     /* masih menghitung turun */

    TIM1->BDTR |= TIM_BDTR_MOE;
    gate_driver_enable();
    return in_time;
}
