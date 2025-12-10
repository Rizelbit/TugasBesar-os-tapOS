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

#define TEMP_BUF 0x00000000

/**
 * @brief Menggulung (scroll) layar ke atas sebanyak 1 baris.
 * Menyalin baris 1-24 ke 0-23, dan membersihkan baris 24.
 */
static void scroll_screen(void) {
    uint8_t *framebuffer = (uint8_t*) FRAMEBUFFER_MEMORY_OFFSET;
    uint16_t line_size_bytes = FRAMEBUFFER_WIDTH * 2; // 80 char * 2 bytes/char

    // 1. Geser semua baris ke atas
    //    (memcpy(dest, src, size))
    memcpy(
        framebuffer,
        framebuffer + line_size_bytes,
        (FRAMEBUFFER_HEIGHT - 1) * line_size_bytes
    );

    // 2. Bersihkan baris terakhir (baris 24)
    uint8_t *last_line = framebuffer + (FRAMEBUFFER_HEIGHT - 1) * line_size_bytes;
    for (uint16_t i = 0; i < FRAMEBUFFER_WIDTH; i++) {
        last_line[i * 2] = ' ';
        last_line[i * 2 + 1] = 0x07;
    }

    uint8_t *second_last_line = framebuffer + (FRAMEBUFFER_HEIGHT - 2) * line_size_bytes;
    for (uint16_t i = 71; i < 80; i++) {
        second_last_line[i * 2] = ' '; 
        second_last_line[i * 2 + 1] = 0x07;
    }

    // 3. Set kursor kembali ke baris terakhir
    k_row = FRAMEBUFFER_HEIGHT - 1;
    k_col = 0;
}

/**
 * @brief Fungsi putchar internal kernel (Syscall 5)
 * Menulis 1 karakter dan memajukan kursor.
 */
void kernel_putchar(char c, uint8_t color) {
    if (c == '\n') {
        k_row++;
        k_col = 0;
    } else if (c == '\b') {
        if (k_col > 0) k_col--;
        framebuffer_write(k_row, k_col, ' ', 0xF, 0); // Hapus karakter
    } else {
        framebuffer_write(k_row, k_col, c, color & 0x0F, color >> 4);
        k_col++;
    }

    // Jika kursor melebihi lebar layar, pindah ke baris baru
    if (k_col >= FRAMEBUFFER_WIDTH) {
        k_col = 0;
        k_row++;
    }

    if (k_row >= FRAMEBUFFER_HEIGHT) {
        scroll_screen();
    }

    // Update kursor fisik
    framebuffer_set_cursor(k_row, k_col);
}

void kernel_puts(const char* str, uint32_t count, uint8_t color) {
    for (uint32_t i = 0; i < count; i++) {
        kernel_putchar(str[i], color);
    }
}

void load_ascii_wallpaper() {
    // 1. Alokasikan page 0 agar bisa kita tulis
    paging_allocate_user_page_frame(&_paging_kernel_page_directory, (void*)TEMP_BUF);
    paging_set_page_flags(&_paging_kernel_page_directory, (void*)TEMP_BUF, false, true);

    // 2. Baca file wallpaper.txt
    struct EXT2DriverRequest request = {
        .buf         = (void*) TEMP_BUF,
        .name        = "wallpaper.txt",
        .name_len    = 13,
        .parent_inode = 1,
        .buffer_size = 0x100000,
    };
    
    if (read(request) == 0) {
        // 3. Print ke layar dengan warna spesial (misal Cyan 0xB)
        // Kita anggap file teks biasa (ASCII)
        char* art = (char*) TEMP_BUF;
        kernel_puts(art, strlen(art), 0xB); 
        kernel_puts("\n\n", 2, 0xF);
    } else {
        kernel_puts("Wallpaper not found.\n", 21, 0xC);
    }
}

// --- FUNGSI DEBUG PRINT ---
void print_debug(const char* str, uint8_t col) {
    int i = 0;
    while (str[i] != '\0') {
        framebuffer_write(0, col + i, str[i], 0xF, 0x1); 
        i++;
    }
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

    // 1. Tampilkan Wallpaper dulu
    load_ascii_wallpaper();

    // 2. Buat request untuk shell (Process Creation)
    char *argv[] = {"shell"};
    struct ProcessCreateRequest request = {
        .executable_path = "shell",
        .argc            = 1,
        .argv            = argv
    };

    // 3. Set TSS Kernel Stack
    set_tss_kernel_current_stack();

    // 4. Buat User Process (PID 1)
    int32_t pid = process_create_user_process(request);
    
    if (pid < 0) {
        framebuffer_write(0, 0, 'E', 0xF, 0x4); // Error
        while(true);
    }

    scheduler_init();
    scheduler_switch_to_next_process();

    while (true);
}