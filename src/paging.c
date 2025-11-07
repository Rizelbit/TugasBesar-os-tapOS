#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "header/stdlib/string.h"
#include "header/memory/paging.h"

/*
 * PERBAIKAN: Gunakan struct PageDirectoryEntry yang baru (32-bit)
 * untuk inisialisasi.
 */
__attribute__((aligned(0x1000), section(".page_directory")))
struct PageDirectory _paging_kernel_page_directory = {
    .table = {
        [0] = { // Identity mapping 0x0 -> 0x0
            .present_bit       = 1,
            .write_bit         = 1,
            .use_pagesize_4_mb = 1,
            .lower_address     = 0,
        },
        [0x300] = { // Higher-half 0xC0000000 -> 0x0
            .present_bit       = 1,
            .write_bit         = 1,
            .use_pagesize_4_mb = 1,
            .lower_address     = 0,
        },
    }
};

static struct PageManagerState page_manager_state = {
    .page_frame_map = {
        [0]                            = true, // Frame 0 dipakai kernel
        [1 ... PAGE_FRAME_MAX_COUNT-1] = false
    },
    .free_page_frame_count = PAGE_FRAME_MAX_COUNT - 1
};

void update_page_directory_entry(
    struct PageDirectory *page_dir,
    void *physical_addr, 
    void *virtual_addr, 
    struct PageDirectoryEntry flag_struct // PERBAIKAN: Tipe parameter diubah
) {
    uint32_t page_index = ((uint32_t) virtual_addr >> 22) & 0x3FF;
    
    // Salin semua flag dari parameter
    page_dir->table[page_index] = flag_struct;
    
    // Timpa (overwrite) dengan alamat fisik yang benar
    page_dir->table[page_index].lower_address = ((uint32_t) physical_addr >> 22) & 0x3FF;

    flush_single_tlb(virtual_addr);
}

void flush_single_tlb(void *virtual_addr) {
    asm volatile("invlpg (%0)" : /* <Empty> */ : "b"(virtual_addr): "memory");
}



/* --- Memory Management --- */
bool paging_allocate_check(uint32_t amount) {
    uint32_t required_frames = (amount + PAGE_FRAME_SIZE - 1) / PAGE_FRAME_SIZE;
    return page_manager_state.free_page_frame_count >= required_frames;
}


bool paging_allocate_user_page_frame(struct PageDirectory *page_dir, void *virtual_addr) {
    uint32_t physical_frame_index = 0;
    bool found = false;
    // Mulai dari 1, karena frame 0 adalah kernel
    for (int i = 1; i < PAGE_FRAME_MAX_COUNT; i++) {
        if (!page_manager_state.page_frame_map[i]) {
            physical_frame_index = i;
            found = true;
            break;
        }
    }

    if (!found) return false;

    // Tandai frame sebagai terpakai
    page_manager_state.page_frame_map[physical_frame_index] = true;
    page_manager_state.free_page_frame_count--;

    // PERBAIKAN: Siapkan flag menggunakan struct 32-bit yang baru
    // Kita inisialisasi semua bit ke 0 dulu
    struct PageDirectoryEntry user_flag = {0}; 
    user_flag.present_bit       = 1;
    user_flag.write_bit         = 1;
    user_flag.user_bit          = 1; // Penting: User bit = 1 agar bisa diakses ring 3
    user_flag.use_pagesize_4_mb = 1;


    // Hitung physical address dari index frame
    void* physical_addr = (void*)(physical_frame_index * PAGE_FRAME_SIZE);

    // Update page directory
    update_page_directory_entry(page_dir, physical_addr, virtual_addr, user_flag);

    return true;
}

bool paging_free_user_page_frame(struct PageDirectory *page_dir, void *virtual_addr) {
    uint32_t page_index = ((uint32_t) virtual_addr >> 22) & 0x3FF;
    
    // Cek apakah page tersebut present
    if (!page_dir->table[page_index].present_bit) {
        return false;
    }

    // Dapatkan physical frame index dari lower_address
    uint32_t physical_frame_index = page_dir->table[page_index].lower_address;

    // Tandai frame sebagai bebas (jika bukan frame 0/kernel)
    if (physical_frame_index != 0 && physical_frame_index < PAGE_FRAME_MAX_COUNT) {
        page_manager_state.page_frame_map[physical_frame_index] = false;
        page_manager_state.free_page_frame_count++;
    }

    // Kosongkan entry di page directory
    // (Cara aman: setel ke 0)
    *((uint32_t*)&page_dir->table[page_index]) = 0;
    
    flush_single_tlb(virtual_addr);

    return true;
}

void paging_set_page_flags(
    struct PageDirectory *page_dir, 
    void *virtual_addr, 
    bool user_bit, 
    bool write_bit
) {
    uint32_t page_index = ((uint32_t) virtual_addr >> 22) & 0x3FF;
    
    // Pastikan halaman itu ada sebelum mengubah flag-nya
    if (page_dir->table[page_index].present_bit) {
        page_dir->table[page_index].user_bit = user_bit ? 1 : 0;
        page_dir->table[page_index].write_bit = write_bit ? 1 : 0;
        
        // Flush TLB agar perubahan flag segera diterapkan
        flush_single_tlb(virtual_addr);
    }
}