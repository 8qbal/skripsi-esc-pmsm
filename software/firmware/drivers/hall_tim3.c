#include "hall_tim3.h"
#include "board.h"

void hall_tim_init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
    (void)RCC->APB1ENR;
    for (unsigned pin = 6; pin <= 8; pin++) {
        gpio_af(GPIOC, pin, 2);
    }
    TIM3->PSC = 84u - 1u;           /* 1 MHz */
    TIM3->ARR = 0xFFFF;             /* 65,5 ms tanpa transisi = diam */
    TIM3->CR2 = TIM_CR2_TI1S;
    /* CH1 menangkap TRC, filter fDTS/32 x 8 = 3 us. */
    TIM3->CCMR1 = TIM_CCMR1_CC1S | TIM_CCMR1_IC1F;
    TIM3->SMCR = TIM_SMCR_TS_2 | TIM_SMCR_SMS_2;    /* TI1F_ED, mode reset */
    TIM3->CCER = TIM_CCER_CC1E;
    TIM3->CR1 = TIM_CR1_URS;        /* UIF hanya dari overflow */
    TIM3->EGR = TIM_EGR_UG;
    TIM3->SR = 0;
    TIM3->CR1 |= TIM_CR1_CEN;
}

void hall_tim_read(hall_sample_t *s)
{
    uint32_t sr, cnt;

    /* Ulangi jika transisi terjadi di antara pembacaan status dan counter. */
    do {
        sr = TIM3->SR;
        cnt = TIM3->CNT;
    } while ((sr ^ TIM3->SR) & (TIM_SR_CC1IF | TIM_SR_UIF));

    s->edge = (sr & TIM_SR_CC1IF) != 0u;
    s->timeout = (sr & TIM_SR_UIF) != 0u;
    s->interval_us = (uint16_t)TIM3->CCR1;
    s->elapsed_us = (uint16_t)cnt;
    TIM3->SR = ~(sr & (TIM_SR_CC1IF | TIM_SR_UIF));
    s->state = (uint8_t)((GPIOC->IDR >> 6) & 7u);
}
