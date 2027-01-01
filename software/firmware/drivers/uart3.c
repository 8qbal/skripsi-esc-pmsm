#include "uart3.h"
#include "board.h"

#define TX_SIZE 4096u
#define RX_SIZE 128u

static char tx[TX_SIZE], rx[RX_SIZE];
static volatile uint32_t tx_w, tx_r, rx_w, rx_r;

void uart_init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_USART3EN;
    (void)RCC->APB1ENR;
    gpio_af(GPIOB, 10, 7);
    gpio_af(GPIOB, 11, 7);
    GPIOB->PUPDR |= 1u << 22;               /* pull-up RX saat kabel lepas */
    USART3->BRR = 42000000u / 500000u;
    USART3->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;
    NVIC_SetPriority(USART3_IRQn, 8);
    NVIC_EnableIRQ(USART3_IRQn);
}

bool uart_write(const char *s, size_t n)
{
    uint32_t w = tx_w;
    if (TX_SIZE - (w - tx_r) < n) {
        return false;
    }
    while (n--) {
        tx[w++ % TX_SIZE] = *s++;
    }
    __DMB();
    tx_w = w;
    USART3->CR1 |= USART_CR1_TXEIE;
    return true;
}

int uart_getc(void)
{
    if (rx_r == rx_w) {
        return -1;
    }
    char c = rx[rx_r % RX_SIZE];
    rx_r++;
    return (unsigned char)c;
}

void USART3_IRQHandler(void)
{
    uint32_t sr = USART3->SR;

    if (sr & (USART_SR_RXNE | USART_SR_ORE)) {
        char c = (char)USART3->DR;
        if (rx_w - rx_r < RX_SIZE) {
            rx[rx_w % RX_SIZE] = c;
            rx_w++;
        }
    }
    if ((USART3->CR1 & USART_CR1_TXEIE) && (sr & USART_SR_TXE)) {
        if (tx_r != tx_w) {
            USART3->DR = (uint8_t)tx[tx_r % TX_SIZE];
            tx_r++;
        } else {
            USART3->CR1 &= ~USART_CR1_TXEIE;
        }
    }
}
