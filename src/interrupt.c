#include "header/cpu/interrupt.h"
#include "header/driver/keyboard.h"
#include "header/cpu/gdt.h" // Diperlukan untuk GDT_KERNEL_DATA_SEGMENT_SELECTOR
#include "header/driver/framebuffer.h" // Diperlukan untuk Page Fault handler

/**
 * Variabel global untuk TSS.
 *
 */
struct TSSEntry _interrupt_tss_entry = {
    .ss0 = GDT_KERNEL_DATA_SEGMENT_SELECTOR,
    .esp0 = 0, // Akan di-set oleh set_tss_kernel_current_stack
};

/**
 * Mengatur stack pointer kernel (esp0) di TSS.
 *
 */
void set_tss_kernel_current_stack(void) {
    uint32_t stack_ptr;
    // Membaca base stack frame (ebp)
    __asm__ volatile ("mov %%ebp, %0": "=r"(stack_ptr) : /* <Empty> */);
    _interrupt_tss_entry.esp0 = stack_ptr;
}

void io_wait(void) {
    out(0x80, 0);
}

void pic_ack(uint8_t irq) {
    if (irq >= 8) out(PIC2_COMMAND, PIC_ACK);
    out(PIC1_COMMAND, PIC_ACK);
}

void pic_remap(void) {
    // Starts the initialization sequence in cascade mode
    out(PIC1_COMMAND, ICW1_INIT | ICW1_ICW4); 
    io_wait();
    out(PIC2_COMMAND, ICW1_INIT | ICW1_ICW4);
    io_wait();
    out(PIC1_DATA, PIC1_OFFSET); // ICW2: Master PIC vector offset
    io_wait();
    out(PIC2_DATA, PIC2_OFFSET); // ICW2: Slave PIC vector offset
    io_wait();
    out(PIC1_DATA, 0b0100); // ICW3: tell Master PIC, slave PIC at IRQ2 (0000 0100)
    io_wait();
    out(PIC2_DATA, 0b0010); // ICW3: tell Slave PIC its cascade identity (0000 0010)
    io_wait();

    out(PIC1_DATA, ICW4_8086);
    io_wait();
    out(PIC2_DATA, ICW4_8086);
    io_wait();

    // Disable all interrupts
    out(PIC1_DATA, PIC_DISABLE_ALL_MASK);
    out(PIC2_DATA, PIC_DISABLE_ALL_MASK);
}

void main_interrupt_handler(struct InterruptFrame frame) {
    switch (frame.int_number) {
        // PERBAIKAN: Menambahkan Page Fault Handler untuk debugging
        //
        case 0xE: // Page Fault
            framebuffer_write(0, 0, 'P', 0xF, 0x4); // 'P' on Red
            framebuffer_write(0, 1, 'F', 0xF, 0x4); // 'F' on Red
            // Halt the system
            __asm__ volatile("cli");
            while(1);
            break;

        case PIC1_OFFSET + IRQ_KEYBOARD: // Vektor 0x21
            keyboard_isr();
            break;
    }

    if (frame.int_number >= PIC1_OFFSET && frame.int_number <= PIC2_OFFSET + 7) {
        pic_ack(frame.int_number);
    }
}

void activate_keyboard_interrupt(void) {
    out(PIC1_DATA, in(PIC1_DATA) & ~(1 << IRQ_KEYBOARD));
}