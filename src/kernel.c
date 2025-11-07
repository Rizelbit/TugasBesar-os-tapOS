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
#include "header/memory/paging.h" // atau header/driver/paging.h

// ... (Include directives di atas kernel_setup tetap sama) ...

extern void load_gdt(struct GDTR* gdtr);
extern struct EXT2Superblock superblock;
extern struct PageDirectory _paging_kernel_page_directory;

// --- FUNGSI DEBUG PRINT ---
// (Kita letakkan di baris 0, kolom 0, Putih di atas Biru)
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

    print_debug("S1:GDT/IDT OK", 0); // Checkpoint 1

    initialize_filesystem_ext2();
    
    print_debug("S2:FS OK", 15); // Checkpoint 2

    // --- Implementasi Chapter 3.2.5 ---
    
    // 1. Install TSS ke GDT
    gdt_install_tss();
    
    // 2. Muat TSS Register (ltr)
    set_tss_register();
    
    print_debug("S3:TSS OK", 24); // Checkpoint 3

    // 3. Alokasikan 4 MiB virtual memory pertama (di 0x0) untuk user program
    paging_allocate_user_page_frame(&_paging_kernel_page_directory, (void*) 0);

    
    // 3a. Ubah ke Halaman Kernel (user=0, write=1)
    paging_set_page_flags(&_paging_kernel_page_directory, (void*) 0, false, true);
    
    print_debug("S4:PageAlloc OK", 33); // Checkpoint 4

    // 4. Baca file "shell" dari filesystem ke memori (sekarang aman)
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
    
    print_debug("S5:Read OK", 48); // Checkpoint 5

    // 4a. Kembalikan ke Halaman User (user=1, write=1) agar Ring 3 bisa mengaksesnya
    paging_set_page_flags(&_paging_kernel_page_directory, (void*) 0, true, true);

    
    // 5. Set TSS $esp pointer dan lompat ke shell
    set_tss_kernel_current_stack();
    
    print_debug("S6:JUMP", 58); // Checkpoint 6
    
    kernel_execute_user_program((void*) 0);
    // --- Akhir Implementasi ---

    // Kita seharusnya tidak pernah sampai di sini
    print_debug("S7:JUMP FAILED", 65);
    while (true);
}