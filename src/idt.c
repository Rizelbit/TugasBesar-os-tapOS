#include "header/cpu/idt.h"
#include "header/cpu/gdt.h"

struct interrupt_descriptor_table interrupt_descriptor_table = {0};

struct IDTR _idt_idtr = {
    .size = sizeof(interrupt_descriptor_table) -1,
    .address = &interrupt_descriptor_table
};


void initialize_idt(void) {
    for (int i = 0;i < ISR_STUB_TABLE_LIMIT;i++){
        // PERBAIKAN: Sesuai buku, hanya syscall 0x30 yang butuh DPL 3
        //
        if (i == 0x30){
            set_interrupt_gate(i, isr_stub_table[i], GDT_KERNEL_CODE_SEGMENT_SELECTOR, 3);
        } else{
            set_interrupt_gate(i, isr_stub_table[i], GDT_KERNEL_CODE_SEGMENT_SELECTOR, 0);
        }
    }
    __asm__ volatile("lidt %0" : : "m"(_idt_idtr));
    __asm__ volatile("sti");
}

void set_interrupt_gate(
    uint8_t  int_vector, 
    void     *handler_address, 
    uint16_t gdt_seg_selector, 
    uint8_t  privilege
) {
    struct IDTGate *idt_int_gate = &interrupt_descriptor_table.table[int_vector];
    
    // PERBAIKAN: Gunakan bitmask & 0xFFFF untuk offset_low 16-bit
    //
    idt_int_gate->offset_low  = (uint32_t)handler_address & 0xFFFF;
    idt_int_gate->segment     = gdt_seg_selector;
    idt_int_gate->_reserved   = 0;
    idt_int_gate->_r_bit1     = INTERRUPT_GATE_R_BIT_1;
    idt_int_gate->_r_bit2     = INTERRUPT_GATE_R_BIT_2;
    idt_int_gate->gate_32     = 1;
    idt_int_gate->_r_bit3     = INTERRUPT_GATE_R_BIT_3;
    idt_int_gate->dpl         = privilege;
    idt_int_gate->present     = 1;
    idt_int_gate->offset_high = (uint32_t)handler_address >> 16;
}