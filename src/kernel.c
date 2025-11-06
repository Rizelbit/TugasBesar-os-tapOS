#include <stdint.h>
#include <stdbool.h>
#include "header/cpu/gdt.h"
#include "header/kernel-entrypoint.h"
#include "header/cpu/idt.h"
#include "header/driver/framebuffer.h"
#include "header/cpu/interrupt.h"
#include "header/driver/keyboard.h"
#include "header/driver/disk.h"
#include "header/driver/paging.h" 

extern void load_gdt(struct GDTR* gdtr);
extern struct EXT2Superblock superblock;

void fb_print(uint8_t row, uint8_t col, char *str) {
    while (*str) {
        framebuffer_write(row, col++, *str, 0xF, 0);
        str++;
    }
}


// Helper mencari karakter terakhir pada suatu baris
uint8_t find_last_col_in_row(uint8_t row) {
    uint8_t *framebuffer = (uint8_t*) FRAMEBUFFER_MEMORY_OFFSET;
    
    for (int col = FRAMEBUFFER_WIDTH - 1; col >= 0; col--) {
        uint16_t index = (row * 80 + col) * 2;
        char c = framebuffer[index];
        
        if (c != ' ') {
            return col + 1;
        }
    }
    
    return 0;
}

void write_status(uint8_t row, const char *msg, bool success) {
    uint8_t fg = success ? 0xA : 0xC;
    for (int i = 0; msg[i] != '\0'; i++) {
        framebuffer_write(row, i, msg[i], fg, 0x0);
    }
}

void hex_to_string(uint16_t value, char* output) {
    const char* hex_chars = "0123456789ABCDEF";
    output[0] = '0';
    output[1] = 'x';
    for(int i = 0; i < 4; i++) {
        output[5 - i] = hex_chars[value & 0xF];
        value >>= 4;
    }
    output[6] = '\0';
}

void kernel_setup(void) {
    // --- SETUP DASAR ---
    load_gdt(&_gdt_gdtr);
    pic_remap();
    initialize_idt();
    activate_keyboard_interrupt();

    framebuffer_clear();
    framebuffer_set_cursor(0, 0);

    // ================= PAGING TEST ======================
    void *test_virtual = (void *)0x40000000;  // Virtual address bebas (1GB)

    if (paging_allocate_check(PAGE_FRAME_SIZE))
        fb_print(0, 0, "CHECK MEMORY: OK");
    else
        fb_print(0, 0, "CHECK MEMORY: FAIL");

    if (paging_allocate_user_page_frame(&_paging_kernel_page_directory, test_virtual))
        fb_print(1, 0, "ALLOC PAGE: SUCCESS");
    else
        fb_print(1, 0, "ALLOC PAGE: FAIL");

    uint32_t *mem = (uint32_t *)test_virtual;
    mem[0] = 0xCAFEBABE;
    uint32_t read = mem[0];

    if (read == 0xCAFEBABE)
        fb_print(2, 0, "MEMORY ACCESS: OK");
    else
        fb_print(2, 0, "MEMORY ACCESS: FAIL");

    if (paging_free_user_page_frame(&_paging_kernel_page_directory, test_virtual))
        fb_print(3, 0, "FREE PAGE: SUCCESS");
    else
        fb_print(3, 0, "FREE PAGE: FAIL");

    // =====================================================

    // Pindahkan deklarasi ROW & COL ke sini ↓↓
    uint8_t row = 5, col = 0;
    framebuffer_set_cursor(row, col);
    keyboard_state_activate();

    while (true) {
        char c;
        get_keyboard_buffer(&c);

        if (c != 0) {
            if (c == '\n') {
                row++;
                col = 0;
            }
            else if (c == '\b') {
                if (col > 0)
                    col--;
                framebuffer_write(row, col, ' ', 0xF, 0);
            }
            else {
                framebuffer_write(row, col++, c, 0xF, 0);
            }

            framebuffer_set_cursor(row, col);
        }
    }
}

