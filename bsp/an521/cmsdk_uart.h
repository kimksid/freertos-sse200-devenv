/* CMSDK APB UART 드라이버 (AN521 UART0, Secure 별칭) */
#ifndef CMSDK_UART_H
#define CMSDK_UART_H
#include <stdint.h>

#define UART0_BASE      0x50200000UL  /* Non-secure 별칭은 0x40200000 */
#define UART0_RX_IRQn   33  /* QEMU 8.2.2 실측: RX=33, 통합 IRQ=42 */
#define UART0_TX_IRQn   32
#define SYSCLK_HZ       25000000UL

/* RX ISR이 받은 바이트를 넘길 콜백 (ISR 문맥에서 호출) */
typedef void (*uart_rx_cb_t)(uint8_t ch, long *higher_prio_woken);

void uart_init(uint32_t baud);
void uart_set_rx_callback(uart_rx_cb_t cb);
void uart_enable_rx_irq(uint8_t nvic_prio);
void uart_putc(char c);
void uart_puts_raw(const char *s);
int  uart_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void uart_printf_lock_init(void);  /* 스케줄러 시작 전에 호출: printf 뮤텍스 */

#endif
