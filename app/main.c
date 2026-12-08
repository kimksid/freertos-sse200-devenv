/* 트랙 R 데모: UART RX ISR → 큐 → 명령 태스크, 하트비트 태스크 (R-FR-04) */
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "cmsdk_uart.h"

/* CMSDK APB 타이머0 (Secure 별칭): 25 MHz 32비트 다운카운터, 측정 전용 */
#define TIMER0_CTRL   (*(volatile uint32_t *)0x50000000UL)
#define TIMER0_VALUE  (*(volatile uint32_t *)0x50000004UL)
#define TIMER0_RELOAD (*(volatile uint32_t *)0x50000008UL)

static QueueHandle_t rx_queue;
static TaskHandle_t hb_task, cmd_task;
static volatile uint32_t hb_count;

static void rx_to_queue(uint8_t ch, long *woken)
{
    BaseType_t w = pdFALSE;
    xQueueSendFromISR(rx_queue, &ch, &w);
    *woken |= w;
}

/* 타이머0 카운트(= CPU 클럭 25 MHz 기준 사이클) */
static uint32_t cycles_now(void) { return 0xFFFFFFFFu - TIMER0_VALUE; }

static void cmd_bench(void)
{
    QueueHandle_t q = xQueueCreate(4, sizeof(uint32_t));
    uint32_t v = 0, sum = 0;
    vTaskSuspendAll();          /* 측정 중 문맥 전환 없음 */
    uint32_t c0 = cycles_now();
    for (uint32_t i = 0; i < 2000; i++) {
        xQueueSend(q, &i, 0);
        xQueueReceive(q, &v, 0);
        sum += v;
    }
    uint32_t c1 = cycles_now();
    xTaskResumeAll();
    vQueueDelete(q);
    uart_printf("bench queue_send_recv x2000 timer_ticks=%lu sum=%lu\n",
                (unsigned long)(c1 - c0), (unsigned long)sum);
}

static void cmd_stats(void)
{
    uart_printf("heap_free=%u heap_min_free=%u\n",
                (unsigned)xPortGetFreeHeapSize(), (unsigned)xPortGetMinimumEverFreeHeapSize());
    uart_printf("stack_hwm_words hb=%u cmd=%u\n",
                (unsigned)uxTaskGetStackHighWaterMark(hb_task),
                (unsigned)uxTaskGetStackHighWaterMark(cmd_task));
}

static void handle_line(const char *line)
{
    if (strcmp(line, "ping") == 0)        uart_printf("pong\n");
    else if (strcmp(line, "uptime") == 0) uart_printf("uptime_ms=%lu\n", (unsigned long)xTaskGetTickCount());
    else if (strcmp(line, "stats") == 0)  cmd_stats();
    else if (strcmp(line, "bench") == 0)  cmd_bench();
    else if (strcmp(line, "help") == 0)   uart_printf("commands: ping uptime stats bench help\n");
    else if (line[0])                     uart_printf("unknown: %s\n", line);
    uart_printf("> ");
}

static void command_task(void *arg)
{
    (void)arg;
    char line[64];
    size_t n = 0;
    uint8_t ch;
    cmd_bench();                    /* 부팅 시 1회: 입력 타이밍 영향 없는 결정적 측정 */
    uart_printf("> ");
    for (;;) {
        xQueueReceive(rx_queue, &ch, portMAX_DELAY);
        if (ch == '\r' || ch == '\n') {
            uart_printf("\n");
            line[n] = '\0';
            handle_line(line);
            n = 0;
        } else if ((ch == 0x7f || ch == '\b') && n) {
            n--;
            uart_printf("\b \b");
        } else if (n < sizeof line - 1 && ch >= 0x20) {
            line[n++] = (char)ch;
            uart_printf("%c", ch);   /* 에코 */
        }
    }
}

static void heartbeat_task(void *arg)
{
    (void)arg;
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(1000));
        uart_printf("[hb] %lu\n", (unsigned long)++hb_count);
    }
}

int main(void)
{
    uart_init(115200);
    TIMER0_RELOAD = 0xFFFFFFFFu;
    TIMER0_VALUE = 0xFFFFFFFFu;
    TIMER0_CTRL = 1u;               /* 측정용 타이머 시작 (인터럽트 없음) */
    uart_printf("\nFreeRTOS %s on mps2-an521 (Cortex-M33 cpu0, Secure)\n", tskKERNEL_VERSION_NUMBER);
    uart_printf_lock_init();
    rx_queue = xQueueCreate(64, 1);
    uart_set_rx_callback(rx_to_queue);
    uart_enable_rx_irq(6 << 5);     /* configMAX_SYSCALL_INTERRUPT_PRIORITY보다 낮은 긴급도 */
    xTaskCreate(command_task, "cmd", 512, NULL, 3, &cmd_task);
    xTaskCreate(heartbeat_task, "hb", 256, NULL, 2, &hb_task);
    vTaskStartScheduler();
    for (;;) { }
}

void vApplicationMallocFailedHook(void) { uart_puts_raw("!! malloc failed\n"); for (;;) { } }
void vApplicationStackOverflowHook(TaskHandle_t t, char *name) { (void)t; uart_puts_raw("!! stack overflow: "); uart_puts_raw(name); for (;;) { } }
void vAssertCalled(const char *file, int line) { taskDISABLE_INTERRUPTS(); uart_printf("!! assert %s:%d\n", file, line); for (;;) { } }
