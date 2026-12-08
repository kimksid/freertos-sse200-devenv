/* AN521 (SSE-200) cpu0, Secure 전용 메모리 배치
 * 코드: SSRAM1 Secure 별칭 0x10000000 (4 MB), QEMU 리셋 시 VTOR=0x10000000
 * 데이터: SSRAM2/3 Secure 별칭 0x38000000 (4 MB) */
MEMORY
{
  CODE (rx)  : ORIGIN = 0x10000000, LENGTH = 4M
  RAM  (rwx) : ORIGIN = 0x38000000, LENGTH = 4M
}
ENTRY(Reset_Handler)
_stack_size = 0x2000;

SECTIONS
{
  .vectors : { KEEP(*(.vectors)) } > CODE
  .text : {
    *(.text*) *(.rodata*)
    KEEP(*(.init)) KEEP(*(.fini))
    . = ALIGN(4);
  } > CODE
  .ARM.exidx : { *(.ARM.exidx*) } > CODE
  _sidata = LOADADDR(.data);
  .data : { _sdata = .; *(.data*) . = ALIGN(4); _edata = .; } > RAM AT > CODE
  .bss (NOLOAD) : { _sbss = .; *(.bss*) *(COMMON) . = ALIGN(4); _ebss = .; } > RAM
  .heap_dummy (NOLOAD) : { . = ALIGN(8); end = .; _end = .; } > RAM
  .stack (NOLOAD) : { . = ALIGN(8); _sstack = .; . += _stack_size; _estack = .; } > RAM
}
