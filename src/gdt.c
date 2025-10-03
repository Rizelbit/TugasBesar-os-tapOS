#include "header/cpu/gdt.h"
#include <stdint.h>
#include <stddef.h>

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