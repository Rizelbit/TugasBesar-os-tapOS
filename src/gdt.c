#include "header/cpu/gdt.h"
#include <stdint.h>
#include <stddef.h>
#include "header/cpu/interrupt.h"

/**
 * global_descriptor_table, predefined GDT.
 * Initial SegmentDescriptor already set properly according to Intel Manual & OSDev.
 * Table entry : [{Null Descriptor}, {Kernel Code}, {Kernel Data (variable, etc)}, ...].
 */
struct GlobalDescriptorTable global_descriptor_table = {
    .table = {
        // [0] - NULL Descriptor
        [0] = {
            .segment_low = 0x0000,
            .base_low = 0x0000,
            .base_mid = 0x00,
            .type_bit = 0,
            .non_system  = 0,
            .dpl         = 0,
            .present     = 0,
            .segment_high = 0,
            .avl         = 0,
            .l           = 0,
            .db          = 0,
            .granularity = 0,
            .base_high   = 0x00
        },

        // [1] - Kernel Code Segment (Selector 0x8)
        [1] = {
            .segment_low = 0xFFFF,
            .base_low    = 0x0000,
            .base_mid    = 0x00,
            .type_bit    = 0b1010,
            .non_system  = 1,
            .dpl         = 0,
            .present     = 1,
            .segment_high = 0xF,
            .avl         = 0,
            .l           = 0,
            .db          = 1,
            .granularity = 1,
            .base_high   = 0x00
        },

        // [2] - Kernel Data Segment (Selector 0x10)
        [2] = {
            .segment_low = 0xFFFF,
            .base_low    = 0x0000,
            .base_mid    = 0x00,
            .type_bit    = 0b0010,
            .non_system  = 1,
            .dpl         = 0,
            .present     = 1,
            .segment_high = 0xF,
            .avl         = 0,
            .l           = 0,
            .db          = 1,
            .granularity = 1,
            .base_high   = 0x00
        }, 

        // [3] - User Code Segment (Selector 0x18)
        [3] = {
            .segment_low = 0xFFFF,
            .base_low    = 0x0000,
            .base_mid    = 0x00,
            .type_bit    = 0b1010, // Code, Read/Execute, Accessed
            .non_system  = 1,
            .dpl         = 3,      // Ring 3
            .present     = 1,
            .segment_high = 0xF,
            .avl         = 0,
            .l           = 0,
            .db          = 1,      // 32-bit
            .granularity = 1,      // 4KB
            .base_high   = 0x00
        },

        // [4] - User Data Segment (Selector 0x20)
        [4] = {
            .segment_low = 0xFFFF,
            .base_low    = 0x0000,
            .base_mid    = 0x00,
            .type_bit    = 0b0010, // Data, Read/Write, Accessed
            .non_system  = 1,
            .dpl         = 3,      // Ring 3
            .present     = 1,
            .segment_high = 0xF,
            .avl         = 0,
            .l           = 0,
            .db          = 1,      // 32-bit
            .granularity = 1,      // 4KB
            .base_high   = 0x00
        },

        // [5] - TSS (Selector 0x28)
        // Diinisialisasi dengan base 0, akan diisi oleh gdt_install_tss()
        [5] = {
            .segment_low  = sizeof(struct TSSEntry) - 1,
            .base_low     = 0,
            .base_mid     = 0,
            .type_bit     = 0x9,
            .non_system   = 0,
            .dpl          = 0,
            .present      = 1,
            .segment_high = (sizeof(struct TSSEntry) - 1) >> 16,
            .avl          = 0,
            .l            = 0,
            .db           = 0,
            .granularity  = 0,
            .base_high    = 0
        }
    }
};

/**
 * _gdt_gdtr, predefined system GDTR. 
 * GDT pointed by this variable is already set to point global_descriptor_table above.
 * From: https://wiki.osdev.org/Global_Descriptor_Table, GDTR.size is GDT size minus 1.
 */
struct GDTR _gdt_gdtr = {
    .size = sizeof(global_descriptor_table) - 1,
    .address = &global_descriptor_table
};

/**
 * Mengisi GDT entry ke-5 (TSS) dengan alamat dari _interrupt_tss_entry
 *
 */
void gdt_install_tss(void) {
    uint32_t base = (uint32_t) &_interrupt_tss_entry;
    global_descriptor_table.table[5].base_high = (base & (0xFF << 24)) >> 24;
    global_descriptor_table.table[5].base_mid  = (base & (0xFF << 16)) >> 16;
    global_descriptor_table.table[5].base_low  = base & 0xFFFF;
}