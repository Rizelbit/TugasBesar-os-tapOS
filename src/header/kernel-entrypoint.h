#ifndef _KERNEL_ENTRYPOINT
#define _KERNEL_ENTRYPOINT

#include "header/cpu/gdt.h"

/**
 * Load GDT from gdtr and complete init for protected mode. This procedure implemented in asm.
 * Note: This procedure will not activate CPU interrupt flag
 * 
 * @param gdtr Pointer to already defined & initialized GDTR
 * @warning Invalid address / definition of GDT will cause bootloop after calling this procedure.
 */
extern void load_gdt(struct GDTR *gdtr);

// Variabel linker dari linker.ld
extern uint32_t _linker_kernel_virtual_addr_start;
extern uint32_t _linker_kernel_virtual_addr_end;
extern uint32_t _linker_kernel_physical_addr_start;
extern uint32_t _linker_kernel_physical_addr_end;
extern uint32_t _linker_kernel_stack_top;

/**
 * Eksekusi user program dari kernel, lompatan satu arah.
 *
 * @param virtual_addr Pointer ke user program yang sudah ada di memori
 */
extern void kernel_execute_user_program(void *virtual_addr);

/**
 * Set tss register menunjuk ke GDT_TSS_SELECTOR dengan ring 0
 *
 */
extern void set_tss_register(void);

#endif