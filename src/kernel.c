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

extern void load_gdt(struct GDTR* gdtr);
extern struct EXT2Superblock superblock;
extern struct PageDirectory _paging_kernel_page_directory;

static uint8_t k_row = 0;
static uint8_t k_col = 0;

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

#define TEMP_BUF 0x00000000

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
    // Inisialisasi dari Chapter 0-2
    load_gdt(&_gdt_gdtr);
    pic_remap();
    initialize_idt();
    activate_keyboard_interrupt();
    framebuffer_clear();
    framebuffer_set_cursor(0, 0);

    // print_debug("S1:GDT/IDT OK", 0); // Checkpoint 1

    initialize_filesystem_ext2();
    
    // print_debug("S2:FS OK", 15); // Checkpoint 2

    load_ascii_wallpaper();

    // --- Implementasi Chapter 3.2.5 ---
    
    // 1. Install TSS ke GDT
    gdt_install_tss();
    
    // 2. Muat TSS Register (ltr)
    set_tss_register();
    
    // print_debug("S3:TSS OK", 24); // Checkpoint 3

    // 3. Alokasikan 4 MiB virtual memory pertama (di 0x0) untuk user program
    paging_allocate_user_page_frame(&_paging_kernel_page_directory, (void*) 0);

    
    // 3a. Ubah ke Halaman Kernel (user=0, write=1)
    paging_set_page_flags(&_paging_kernel_page_directory, (void*) 0, false, true);
    
    // print_debug("S4:PageAlloc OK", 33); // Checkpoint 4

    // 4. Baca file "shell" dari filesystem ke memori
    struct EXT2DriverRequest request = {
        .buf         = (void*) 0, // Alamat virtual 0x0
        .name        = "shell",
        .name_len    = 5,
        .parent_inode = 1, // Asumsi parent adalah root (inode 1)
        .buffer_size = 0x100000, // Alokasi buffer 1MB untuk shell
    };
    
    // Cek apakah 'shell' ada
    if (read(request) != 0) {
        // Jika gagal, tampilkan ERR NF dan berhenti
        framebuffer_write(0, 0, 'E', 0xF, 0x4);
        framebuffer_write(0, 1, 'R', 0xF, 0x4);
        framebuffer_write(0, 2, 'R', 0xF, 0x4);
        framebuffer_write(0, 4, 'N', 0xF, 0x4);
        framebuffer_write(0, 5, 'F', 0xF, 0x4); // Shell Not Found
        while(1);
    }
    
    // print_debug("S5:Read OK", 48); // Checkpoint 5

    // 4a. Kembalikan ke Halaman User (user=1, write=1) agar Ring 3 bisa mengaksesnya
    paging_set_page_flags(&_paging_kernel_page_directory, (void*) 0, true, true);

    
    // 5. Set TSS $esp pointer dan lompat ke shell
    set_tss_kernel_current_stack();
    
    // print_debug("S6:JUMP", 58); // Checkpoint 6
    
    kernel_execute_user_program((void*) 0);
    // --- Akhir Implementasi ---

    // print_debug("S7:JUMP FAILED", 65);
    while (true);
}