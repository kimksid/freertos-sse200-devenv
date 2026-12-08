/* AN521 cpu0 스타트업: 벡터 테이블, 리셋 핸들러 */
#include <stdint.h>

extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, _estack;
extern int main(void);

/* FreeRTOS ARM_CM33_NTZ 포트가 제공하는 핸들러 */
extern void SVC_Handler(void);
extern void PendSV_Handler(void);
extern void SysTick_Handler(void);
/* bsp UART 드라이버 */
extern void UART0_RX_IRQHandler(void);

void Reset_Handler(void);
void Default_Handler(void);
void HardFault_Handler(void);

#define NUM_IRQ 96

__attribute__((section(".vectors"), used))
void (*const vector_table[16 + NUM_IRQ])(void) = {
    [0]  = (void (*)(void))&_estack,
    [1]  = Reset_Handler,
    [2]  = Default_Handler,   /* NMI */
    [3]  = HardFault_Handler,
    [4]  = Default_Handler,   /* MemManage */
    [5]  = Default_Handler,   /* BusFault */
    [6]  = Default_Handler,   /* UsageFault */
    [7]  = Default_Handler,   /* SecureFault */
    [11] = SVC_Handler,
    [12] = Default_Handler,   /* DebugMon */
    [14] = PendSV_Handler,
    [15] = SysTick_Handler,
    [16 + 33] = UART0_RX_IRQHandler, /* UART0 RX = IRQ 33 (QEMU 실측) */
};

void Reset_Handler(void)
{
    uint32_t *src = &_sidata, *dst = &_sdata;
    while (dst < &_edata) *dst++ = *src++;
    for (dst = &_sbss; dst < &_ebss;) *dst++ = 0;
    /* 비어 있는 벡터 슬롯을 Default_Handler로 보지 않으므로 VTOR만 명시 */
    *(volatile uint32_t *)0xE000ED08 = (uint32_t)vector_table;
    main();
    for (;;) { }
}

void Default_Handler(void) { for (;;) { } }

void HardFault_Handler(void)
{
    extern void uart_puts_raw(const char *s);
    uart_puts_raw("\r\n!! HardFault\r\n");
    for (;;) { }
}
