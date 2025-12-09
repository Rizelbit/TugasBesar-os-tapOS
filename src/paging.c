#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "header/stdlib/string.h"
#include "header/memory/paging.h"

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
    struct PageDirectoryEntry flag_struct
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

struct PageDirectory* paging_create_new_page_directory(void) {
    uint32_t physical_frame_index = 0;
    bool found = false;
    for (int i = 1; i < PAGE_FRAME_MAX_COUNT; i++) {
        if (!page_manager_state.page_frame_map[i]) {
            physical_frame_index = i;
            found = true;
            break;
        }
    }
    if (!found) return NULL;

    page_manager_state.page_frame_map[physical_frame_index] = true;
    page_manager_state.free_page_frame_count--;

    // Alamat fisik PD baru
    void* phys_addr = (void*)(physical_frame_index * PAGE_FRAME_SIZE);

    // Agar bisa ditulis, kita petakan phys_addr ke virtual 0x0 (Temporary)
    // di Page Directory Kernel saat ini.
    struct PageDirectoryEntry flags = {
        .present_bit = 1,
        .write_bit   = 1,
        .use_pagesize_4_mb = 1,
        .lower_address = physical_frame_index 
    };
    
    // Simpan entry lama 0x0
    struct PageDirectoryEntry old_entry = _paging_kernel_page_directory.table[0];
    
    // Update mapping sementara
    _paging_kernel_page_directory.table[0] = flags;
    flush_single_tlb((void*)0);

    // Sekarang virtual 0x0 menunjuk ke frame baru. Kita bisa memset.
    struct PageDirectory* new_pd_virt = (struct PageDirectory*) 0;
    memset(new_pd_virt, 0, sizeof(struct PageDirectory));

    // Copy Kernel Higher Half (wajib agar kernel tetap jalan saat switch ke PD ini)
    // Offset 0x300 = 768 (mulai 3GB)
    for (unsigned int i = 0x300; i < 1024; i++) {
        new_pd_virt->table[i] = _paging_kernel_page_directory.table[i];
    }

    // Kembalikan mapping 0x0 ke aslinya (Identity Map 0-4MB)
    _paging_kernel_page_directory.table[0] = old_entry;
    flush_single_tlb((void*)0);

    // Kembalikan ALAMAT FISIK (karena akan dimasukkan ke CR3 / diedit lewat mapping)
    return (struct PageDirectory*) phys_addr;
}

bool paging_free_page_directory(struct PageDirectory *page_dir) {
    uint32_t phys_addr = (uint32_t)page_dir;
    uint32_t frame_index = phys_addr / PAGE_FRAME_SIZE;

    if (frame_index > 0 && frame_index < PAGE_FRAME_MAX_COUNT) {
        page_manager_state.page_frame_map[frame_index] = false;
        page_manager_state.free_page_frame_count++;
        return true;
    }
    return false;
}

struct PageDirectory* paging_get_current_page_directory_addr(void) {
    uint32_t cr3;
    asm volatile("mov %%cr3, %0" : "=r"(cr3));
    return (struct PageDirectory*) cr3;
}

void paging_use_page_directory(struct PageDirectory *page_dir_virtual_addr) {
    asm volatile("mov %0, %%cr3" : : "r"(page_dir_virtual_addr) : "memory");
}