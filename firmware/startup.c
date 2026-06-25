/*
 * startup.c — minimal Cortex-M startup (vector table + reset handler).
 *
 * Normally the chip vendor ships this. We hand-roll a tiny one so the example
 * is self-contained and needs no vendor BSP to build.
 */
#include <stdint.h>

extern int main(void);

/* Symbols provided by the linker script (linker.ld). */
extern uint32_t _sidata; /* start of .data init values in flash */
extern uint32_t _sdata;  /* start of .data in RAM                */
extern uint32_t _edata;  /* end of .data in RAM                  */
extern uint32_t _sbss;   /* start of .bss in RAM                 */
extern uint32_t _ebss;   /* end of .bss in RAM                   */
extern uint32_t _estack; /* top of stack                         */

void Reset_Handler(void) {
    /* Copy initialised data from flash to RAM. */
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;
    /* cppcheck-suppress comparePointers  # linker symbols are addresses, not C objects */
    while (dst < &_edata) {
        *dst++ = *src++;
    }
    /* Zero the .bss section. */
    /* cppcheck-suppress comparePointers  # linker symbols are addresses, not C objects */
    for (uint32_t *p = &_sbss; p < &_ebss; p++) {
        *p = 0;
    }
    main();
    for (;;) {
    }
}

static void Default_Handler(void) {
    for (;;) {
    }
}

/* The vector table. Cortex-M needs at least the initial SP and reset vector. */
__attribute__((section(".isr_vector"))) const void *vector_table[] = {
    (void *)&_estack,                               /* initial stack pointer */
    (void *)Reset_Handler, (void *)Default_Handler, /* NMI       */
    (void *)Default_Handler,                        /* HardFault */
};
