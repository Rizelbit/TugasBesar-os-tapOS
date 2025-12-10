#include <stdint.h>
#include <stdbool.h>
#include "header/cpu/gdt.h"
#include "header/kernel-entrypoint.h"
#include "header/cpu/idt.h"
#include "header/driver/framebuffer.h"
#include "header/cpu/interrupt.h"
#include "header/driver/keyboard.h"
#include "header/driver/disk.h"
#include "header/filesystem/ext2.h"
#include "header/stdlib/string.h"
#include "header/memory/paging.h"
#include "header/process/process.h"
#include "header/scheduler/scheduler.h"

extern void load_gdt(struct GDTR* gdtr);
extern struct EXT2Superblock superblock;
extern struct PageDirectory _paging_kernel_page_directory;

static uint8_t k_row = 0;
static uint8_t k_col = 0;

/**
 * @brief Menggulung (scroll) layar ke atas sebanyak 1 baris.
 */
static void scroll_screen(void) {
    uint8_t *framebuffer = (uint8_t*) FRAMEBUFFER_MEMORY_OFFSET;
    uint16_t line_size_bytes = FRAMEBUFFER_WIDTH * 2;

    // Geser baris 1-24 ke 0-23
    memcpy(framebuffer, framebuffer + line_size_bytes, (FRAMEBUFFER_HEIGHT - 1) * line_size_bytes);

    // Bersihkan baris terakhir
    uint8_t *last_line = framebuffer + (FRAMEBUFFER_HEIGHT - 1) * line_size_bytes;
    for (uint16_t i = 0; i < FRAMEBUFFER_WIDTH; i++) {
        last_line[i * 2] = ' ';
        last_line[i * 2 + 1] = 0x07;
    }

    // Reset kursor baris terakhir
    k_row = FRAMEBUFFER_HEIGHT - 1;
    k_col = 0;
    framebuffer_set_cursor(k_row, k_col);
}

void kernel_putchar(char c, uint8_t color) {
    if (c == '\n') {
        k_row++;
        k_col = 0;
    } else if (c == '\b') {
        if (k_col > 0) k_col--;
        framebuffer_write(k_row, k_col, ' ', 0xF, 0);
    } else {
        framebuffer_write(k_row, k_col, c, color & 0x0F, color >> 4);
        k_col++;
    }

    if (k_col >= FRAMEBUFFER_WIDTH) {
        k_col = 0;
        k_row++;
    }

    if (k_row >= FRAMEBUFFER_HEIGHT) {
        scroll_screen();
    }

    framebuffer_set_cursor(k_row, k_col);
}

void kernel_puts(const char* str, uint32_t count, uint8_t color) {
    for (uint32_t i = 0; i < count; i++) {
        kernel_putchar(str[i], color);
    }
}

void show_splash_screen() {
    framebuffer_clear();
    
    for(int i=0; i<FRAMEBUFFER_WIDTH*FRAMEBUFFER_HEIGHT; i++) {
        framebuffer_write(i/FRAMEBUFFER_WIDTH, i%FRAMEBUFFER_WIDTH, ' ', 0xF, 0x1);
    }

    // Logo ASCII
    const char* logo[] = {
        "  _________    ____  ____  _____ ",
        " |__   __| |  |  _ \\/ __ \\/ ____|",
        "    | |/ _` |  | |_) | | | | (___  ",
        "    | | (_| |  |  __/| |_| |\\___ \\ ",
        "    |_|\\__,_|  |_|    \\____/|____/ ",
        "                                   "
    };

    int start_row = 8;
    for (int i=0; i<6; i++) {
        int col = (FRAMEBUFFER_WIDTH - strlen(logo[i])) / 2;
        int r = start_row + i;
        // FIX 1: Mengubah 'int j' menjadi 'uint32_t j'
        for(uint32_t j=0; j<strlen(logo[i]); j++) { 
            framebuffer_write(r, col + j, logo[i][j], 0xE, 0x1); // Kuning on Biru
        }
    }

    const char* msg = "Initializing System... Please Wait.";
    int msg_col = (FRAMEBUFFER_WIDTH-strlen(msg))/2;
    for(uint32_t j=0; j<strlen(msg); j++) {
        framebuffer_write(16, msg_col + j, msg[j], 0xF, 0x1);
    }

    framebuffer_write(18, 29, '[', 0xF, 0x1);
    framebuffer_write(18, 50, ']', 0xF, 0x1);
    
    for(int i=0; i<20; i++) {
        framebuffer_write(18, 30+i, '=', 0xA, 0x1); // Hijau
        for(volatile int d=0; d<3000000; d++); // Delay loop
    }
    
    // Clear screen sebelum masuk shell agar bersih
    framebuffer_clear();
    k_row = 0; k_col = 0; // Reset kursor kernel
    framebuffer_set_cursor(0,0);
}

void kernel_setup(void) {
    load_gdt(&_gdt_gdtr);
    pic_remap();
    initialize_idt();
    activate_keyboard_interrupt();
    framebuffer_clear();
    framebuffer_set_cursor(0, 0);

    initialize_filesystem_ext2();
    gdt_install_tss();
    set_tss_register();

    show_splash_screen();

    // --- SETUP PROCESS SHELL ---
    char *argv[] = {"shell"};
    struct ProcessCreateRequest request = {
        .executable_path = "shell",
        .argc            = 1,
        .argv            = argv
    };

    set_tss_kernel_current_stack();
    int32_t pid = process_create_user_process(request);
    
    if (pid < 0) {
        // Jika shell gagal, print error (menggunakan fungsi kernel_puts yang sudah ada scrolling)
        kernel_puts("PANIC: Failed to create shell process\n", 34, 0xC);
        while(true);
    }

    scheduler_init();
    scheduler_switch_to_next_process();

    while (true);
}