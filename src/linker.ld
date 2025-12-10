ENTRY(loader)                /* the name of the entry label */
/* Relocation address 0xC0010000, but load address (physical location) 0x100000 */
SECTIONS {
    /* Relocation address is 0xC0100000 (Higher Half), 
       but load address (LMA) is 0x00100000 (Physical) */
    . = 0xC0100000;

    .multiboot ALIGN (0x1000) : AT (ADDR (.multiboot) - 0xC0000000) {
        *(.multiboot)        /* GRUB multiboot header */
    }

    .setup.text ALIGN (0x1000) : AT (ADDR (.setup.text) - 0xC0000000) {
        *(.setup.text)       /* setup code for paging needs to be in lower half physically */
    }

    .text ALIGN (0x1000) : AT (ADDR (.text) - 0xC0000000) {
        *(.text)             /* all text sections from all files */
    }

    /* Section khusus untuk Page Directory (Alignment) */
    .page_directory ALIGN (0x1000) : AT (ADDR (.page_directory) - 0xC0000000) {
        *(.page_directory)
    }

    .rodata ALIGN (0x1000) : AT (ADDR (.rodata) - 0xC0000000) {
        *(.rodata*)          /* all read-only data sections from all files */
    }

    .data ALIGN (0x1000) : AT (ADDR (.data) - 0xC0000000) {
        *(.data)             /* all data sections from all files */
    }

    .bss ALIGN (0x1000) : AT (ADDR (.bss) - 0xC0000000) {
        *(COMMON)            /* all COMMON sections from all files */
        
        /* --- PERBAIKAN KRITIS --- */
        /* Hapus baris "bin/kernel-entrypoint.o(.bss)" yang redundan */
        /* *(.bss) sudah mencakup kernel_stack */
        *(.bss .bss.*)       /* all bss sections from all files */
        
        _linker_kernel_stack_top = .;
    }
}