#include <stdint.h>
#include <stdbool.h>
#include "header/cpu/gdt.h"
#include "header/kernel-entrypoint.h"
#include "header/cpu/idt.h"
#include "header/driver/framebuffer.h"
#include "header/cpu/interrupt.h"
#include "header/driver/keyboard.h"
#include "header/driver/disk.h" 
extern void load_gdt(struct GDTR* gdtr);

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

void kernel_setup(void) {
    load_gdt(&_gdt_gdtr);
    pic_remap();
    initialize_idt();
    activate_keyboard_interrupt();
    
    framebuffer_clear();
    framebuffer_set_cursor(0, 0);
   
    uint8_t row = 0, col = 0;
    keyboard_state_activate();
    
    while (true) {
        char c;
        get_keyboard_buffer(&c);
        
        if (c != 0) {
            // Enter (pindah baris baru)
            if (c == '\n') {
                row++;
                col = 0;
                
                if (row >= FRAMEBUFFER_HEIGHT) {
                    row = FRAMEBUFFER_HEIGHT - 1;
                }
            }
            // Backspace
            else if (c == '\b') {
                if (col > 0) {
                    col--;
                } 
                else if (row > 0) {
                    row--;
                    col = find_last_col_in_row(row);  
                }

                // Hapus karakter di posisi sekarang
                framebuffer_write(row, col, ' ', 0x7, 0x0);
            }
            else {
                // Karakter biasa
                framebuffer_write(row, col, c, 0x7, 0x0);
                
                col++;
                
                if (col >= FRAMEBUFFER_WIDTH) {
                    col = 0;
                    row++;
                    
                    if (row >= FRAMEBUFFER_HEIGHT) {
                        row = FRAMEBUFFER_HEIGHT - 1;
                    }
                }
            }
            
            framebuffer_set_cursor(row, col);
        }
    }
}