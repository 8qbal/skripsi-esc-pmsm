#include "board.h"

static void mode(GPIO_TypeDef *p, unsigned pin, uint32_t m)
{
    p->MODER = (p->MODER & ~(3u << (2u * pin))) | (m << (2u * pin));
}

void gpio_analog(GPIO_TypeDef *p, unsigned pin) { mode(p, pin, 3u); }
void gpio_output(GPIO_TypeDef *p, unsigned pin) { mode(p, pin, 1u); }

void gpio_af(GPIO_TypeDef *p, unsigned pin, unsigned af)
{
    unsigned sh = 4u * (pin & 7u);
    p->AFR[pin >> 3] = (p->AFR[pin >> 3] & ~(0xFu << sh)) | (af << sh);
    p->OSPEEDR |= 2u << (2u * pin);
    mode(p, pin, 2u);
}

void board_gate_safe(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN;
    (void)RCC->AHB1ENR;
    gate_driver_disable();          /* isi latch dulu, baru jadikan keluaran */
    gpio_output(GPIOB, 5);
}

bool board_clock_init(void)
{
    /* Y3 osilator aktif 8 MHz pada OSC_IN, jadi mode bypass. */
    RCC->CR |= RCC_CR_HSEBYP;
    RCC->CR |= RCC_CR_HSEON;
    for (uint32_t n = 0; !(RCC->CR & RCC_CR_HSERDY); n++) {
        if (n > 1000000u) {
            return false;
        }
    }
    RCC->APB1ENR |= RCC_APB1ENR_PWREN;
    (void)RCC->APB1ENR;
    PWR->CR |= PWR_CR_VOS;
    FLASH->ACR = FLASH_ACR_LATENCY_5WS | FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN;

    /* 8 MHz / 8 * 336 / 2 = 168 MHz. */
    RCC->PLLCFGR = 8u | (336u << RCC_PLLCFGR_PLLN_Pos) | RCC_PLLCFGR_PLLSRC_HSE
                 | (7u << RCC_PLLCFGR_PLLQ_Pos);
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY)) { }
    /* APB1 42 MHz (timer 84), APB2 84 MHz (timer 168). */
    RCC->CFGR = RCC_CFGR_PPRE1_DIV4 | RCC_CFGR_PPRE2_DIV2;
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) { }
    SystemCoreClockUpdate();

    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    return true;
}

void board_gpio_init(void)
{
    gpio_output(GPIOB, 0);
    gpio_output(GPIOB, 1);
    /* PA4 terhubung ke PB11 dan PA7 ke PB10 di papan. Biarkan analog agar tidak
     * berebut dengan USART3. */
    gpio_analog(GPIOA, 4);
    gpio_analog(GPIOA, 7);
}

void board_watchdog_start(void)
{
    DBGMCU->APB1FZ |= DBGMCU_APB1_FZ_DBG_IWDG_STOP;
    IWDG->KR = 0x5555;
    IWDG->PR = 0;           /* LSI ~32 kHz / 4 */
    IWDG->RLR = 400;        /* ~50 ms */
    IWDG->KR = 0xCCCC;
}

/* Dipanggil __libc_init_array. Tidak ada konstruktor lama yang perlu dijalankan. */
void _init(void);
void _init(void) { }
