# 트랙 R 빌드: make / make run / make debug / make test / make perf
CROSS   ?= arm-none-eabi-
CC      := $(CROSS)gcc
SIZE    := $(CROSS)size
QEMU    ?= qemu-system-arm
KERNEL  := third_party/FreeRTOS-Kernel
PORT    := $(KERNEL)/portable/GCC/ARM_CM33_NTZ/non_secure
BUILD   := build
ELF     := $(BUILD)/app.elf

SRCS := app/main.c bsp/an521/startup.c bsp/an521/cmsdk_uart.c \
        $(KERNEL)/tasks.c $(KERNEL)/queue.c $(KERNEL)/list.c \
        $(KERNEL)/portable/MemMang/heap_4.c $(PORT)/port.c $(PORT)/portasm.c
OBJS := $(patsubst %.c,$(BUILD)/%.o,$(SRCS))

CPU     := -mcpu=cortex-m33 -mthumb -mfloat-abi=soft
CFLAGS  := $(CPU) -Os -g3 -std=gnu11 -Wall -Wextra -ffunction-sections -fdata-sections -MMD -MP \
           -Iapp -Ibsp/an521 -I$(KERNEL)/include -I$(PORT)
LDFLAGS := $(CPU) -T bsp/an521/an521.ld -nostartfiles --specs=nano.specs --specs=nosys.specs \
           -Wl,--gc-sections -Wl,-Map=$(BUILD)/app.map -Wl,--print-memory-usage

QEMU_ARGS := -machine mps2-an521 -cpu cortex-m33 -nographic -monitor none -serial stdio

.PHONY: all run debug test perf clean
all: $(ELF)

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJS) bsp/an521/an521.ld
	$(CC) $(LDFLAGS) $(OBJS) -o $@
	$(SIZE) $@

run: $(ELF)       ## 종료: Ctrl+A 다음 X 가 아니라 Ctrl+C (monitor none)
	$(QEMU) $(QEMU_ARGS) -kernel $(ELF)

debug: $(ELF)     ## GDB 대기 (localhost:1234)
	$(QEMU) $(QEMU_ARGS) -kernel $(ELF) -s -S

test: $(ELF)
	python3 tests/test_uart.py $(ELF)

perf: $(ELF)
	python3 perf/report.py $(ELF)

clean:
	rm -rf $(BUILD)
-include $(OBJS:.o=.d)
