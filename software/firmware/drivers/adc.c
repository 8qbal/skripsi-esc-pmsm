#include "adc.h"
#include "board.h"

static void setup(ADC_TypeDef *a, unsigned first, unsigned second)
{
    a->CR1 = ADC_CR1_SCAN;
    a->CR2 = ADC_CR2_JEXTEN_0 | ADC_CR2_JEXTSEL_0;      /* tepi naik TIM1_TRGO */
    a->SMPR1 = (1u << ADC_SMPR1_SMP10_Pos) | (1u << ADC_SMPR1_SMP11_Pos)
             | (1u << ADC_SMPR1_SMP12_Pos) | (1u << ADC_SMPR1_SMP13_Pos)
             | (1u << ADC_SMPR1_SMP14_Pos);             /* 15 siklus */
    a->SMPR2 = 1u << ADC_SMPR2_SMP3_Pos;
    /* Dua konversi: urutannya JSQ3 lalu JSQ4. */
    a->JSQR = (1u << ADC_JSQR_JL_Pos) | (first << ADC_JSQR_JSQ3_Pos)
            | (second << ADC_JSQR_JSQ4_Pos);
}

void adc_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN | RCC_APB2ENR_ADC2EN | RCC_APB2ENR_ADC3EN;
    (void)RCC->APB2ENR;
    for (unsigned pin = 0; pin <= 4; pin++) {
        gpio_analog(GPIOC, pin);
    }
    gpio_analog(GPIOA, 3);

    ADC->CCR = ADC_CCR_ADCPRE_0;    /* 84 / 4 = 21 MHz, mode independen */
    setup(ADC1, 10, 13);            /* arus U, Vbus */
    setup(ADC2, 11, 14);            /* arus V, suhu motor */
    setup(ADC3, 12, 3);             /* arus W, suhu MOSFET */
    ADC1->CR1 |= ADC_CR1_JEOCIE;
    ADC1->CR2 |= ADC_CR2_ADON;
    ADC2->CR2 |= ADC_CR2_ADON;
    ADC3->CR2 |= ADC_CR2_ADON;
    for (uint32_t t = DWT->CYCCNT; DWT->CYCCNT - t < 1680u; ) { }   /* 10 us */
}

void adc_read(adc_raw_t *r)
{
    /* Ketiganya mulai bersamaan; selisih selesainya beberapa siklus. Dibatasi agar
     * ISR tidak menggantung. */
    for (int n = 0; n < 50 && !((ADC2->SR & ADC_SR_JEOC) && (ADC3->SR & ADC_SR_JEOC)); n++) { }
    r->cur[0] = (uint16_t)ADC1->JDR1;
    r->cur[1] = (uint16_t)ADC2->JDR1;
    r->cur[2] = (uint16_t)ADC3->JDR1;
    r->vbus = (uint16_t)ADC1->JDR2;
    r->t_motor = (uint16_t)ADC2->JDR2;
    r->t_mos = (uint16_t)ADC3->JDR2;
    ADC1->SR = ~(uint32_t)(ADC_SR_JEOC | ADC_SR_JSTRT);
    ADC2->SR = ~(uint32_t)(ADC_SR_JEOC | ADC_SR_JSTRT);
    ADC3->SR = ~(uint32_t)(ADC_SR_JEOC | ADC_SR_JSTRT);
}
