/* CMSDK APB UART 드라이버: TX 폴링, RX 인터럽트, printf */
#include <stdarg.h>
#include <stdio.h>
#include "cmsdk_uart.h"
#include "FreeRTOS.h"
#include "semphr.h"

typedef struct {
    volatile uint32_t DATA;      /* 0x00 */
    volatile uint32_t STATE;     /* 0x04 bit0 TX full, bit1 RX full */
    volatile uint32_t CTRL;      /* 0x08 bit0 TXEN, bit1 RXEN, bit2 TXIE, bit3 RXIE */
    volatile uint32_t INTSTATUS; /* 0x0C 읽기: 상태, 쓰기 1: 클리어 (bit0 TX, bit1 RX) */
    volatile uint32_t BAUDDIV;   /* 0x10 */
} cmsdk_uart_t;

#define UART0 ((cmsdk_uart_t *)UART0_BASE)
#define NVIC_ISER(n) (*(volatile uint32_t *)(0xE000E100UL + 4 * (n)))
#define NVIC_IPR8(n) (*(volatile uint8_t  *)(0xE000E400UL + (n)))

static uart_rx_cb_t rx_cb;
static SemaphoreHandle_t tx_lock;

void uart_init(uint32_t baud)
{
    UART0->CTRL = 0;
    UART0->BAUDDIV = SYSCLK_HZ / baud;   /* 최소 16 */
    UART0->INTSTATUS = 0xF;
    UART0->CTRL = 0x3;                   /* TX, RX 사용 */
}

void uart_set_rx_callback(uart_rx_cb_t cb) { rx_cb = cb; }

void uart_enable_rx_irq(uint8_t nvic_prio)
{
    NVIC_IPR8(UART0_RX_IRQn) = nvic_prio;
    UART0->CTRL |= (1u << 3);            /* RX 인터럽트 */
    NVIC_ISER(UART0_RX_IRQn / 32) = 1u << (UART0_RX_IRQn % 32);
}

void UART0_RX_IRQHandler(void)
{
    long woken = 0;
    UART0->INTSTATUS = (1u << 1);
    while (UART0->STATE & (1u << 1)) {
        uint8_t ch = (uint8_t)UART0->DATA;
        if (rx_cb) rx_cb(ch, &woken);
    }
    portYIELD_FROM_ISR(woken);
}

void uart_putc(char c)
{
    while (UART0->STATE & 1u) { }
    UART0->DATA = (uint8_t)c;
}

void uart_puts_raw(const char *s)
{
    for (; *s; s++) {
        if (*s == '\n') uart_putc('\r');
        uart_putc(*s);
    }
}

void uart_printf_lock_init(void) { tx_lock = xSemaphoreCreateMutex(); }

int uart_printf(const char *fmt, ...)
{
    static char buf[256];
    int locked = tx_lock && xTaskGetSchedulerState() == taskSCHEDULER_RUNNING;
    if (locked) xSemaphoreTake(tx_lock, portMAX_DELAY);
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    uart_puts_raw(buf);
    if (locked) xSemaphoreGive(tx_lock);
    return n;
}
