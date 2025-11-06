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

void kernel_setup(void) {
    load_gdt(&_gdt_gdtr);
    pic_remap();
    initialize_idt();
    activate_keyboard_interrupt();
    framebuffer_clear();
    framebuffer_set_cursor(0, 0);

    framebuffer_write(0, 0, 'P', 0xA, 0x0);
    framebuffer_write(0, 1, 'a', 0xA, 0x0);
    framebuffer_write(0, 2, 'g', 0xA, 0x0);
    framebuffer_write(0, 3, 'i', 0xA, 0x0);
    framebuffer_write(0, 4, 'n', 0xA, 0x0);
    framebuffer_write(0, 5, 'g', 0xA, 0x0);
    framebuffer_write(0, 7, 'O', 0xA, 0x0);
    framebuffer_write(0, 8, 'K', 0xA, 0x0);

    // Test 1: Cek apakah kita sudah di Higher Half Kernel
    // Variabel ini harusnya beralamat di sekitar 0xC0xxxxxx
    uint32_t kernel_addr_check = (uint32_t)&kernel_setup;
    if ((kernel_addr_check & 0xC0000000) == 0xC0000000) {
        framebuffer_write(1, 0, 'H', 0xA, 0x0);
        framebuffer_write(1, 1, 'H', 0xA, 0x0);
        framebuffer_write(1, 2, ' ', 0xA, 0x0);
        framebuffer_write(1, 3, 'O', 0xA, 0x0);
        framebuffer_write(1, 4, 'K', 0xA, 0x0);
    }

    // Test 2: Alokasi Page Baru untuk User (misal di virtual address 0x500000 = 5MB)
    // Virtual address harus aligned 4MB untuk 1-level paging ini jika menggunakan fungsi kita yang sederhana
    // Tapi fungsi allocate kita menerima sembarang address lalu di-rounding ke bawah oleh bitshift >> 22.
    // Mari coba alokasikan virtual address 0x400000 (4MB), karena 0x0 - 4MB tadinya dipakai identity map tapi sudah di-invalidate di assembly.
    void* vaddr = (void*)0x400000;
    bool alloc_success = paging_allocate_user_page_frame(&_paging_kernel_page_directory, vaddr);
    
    if (alloc_success) {
        // Coba tulis ke memori baru tersebut
        uint8_t* ptr = (uint8_t*)vaddr;
        *ptr = 'A'; 
        
        // Baca kembali untuk verifikasi
        if (*ptr == 'A') {
             framebuffer_write(2, 0, 'A', 0xA, 0x0);
             framebuffer_write(2, 1, 'l', 0xA, 0x0);
             framebuffer_write(2, 2, 'l', 0xA, 0x0);
             framebuffer_write(2, 3, 'o', 0xA, 0x0);
             framebuffer_write(2, 4, 'c', 0xA, 0x0);
             framebuffer_write(2, 6, 'O', 0xA, 0x0);
             framebuffer_write(2, 7, 'K', 0xA, 0x0);
        }
    }

    while (true);
}