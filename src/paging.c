#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "header/stdlib/string.h"
#include "header/memory/paging.h"

__attribute__((aligned(0x1000))) struct PageDirectory _paging_kernel_page_directory = {
    .table = {
        [0] = {
            .flag.present_bit       = 1,
            .flag.write_bit         = 1,
            .flag.use_pagesize_4_mb = 1,
            .lower_address          = 0,
        },
        [0x300] = {
            .flag.present_bit       = 1,
            .flag.write_bit         = 1,
            .flag.use_pagesize_4_mb = 1,
            .lower_address          = 0,
        },
    }
};

static struct PageManagerState page_manager_state = {
    .page_frame_map = {
        [0]                            = true,
        [1 ... PAGE_FRAME_MAX_COUNT-1] = false
    },
    .free_page_frame_count = PAGE_FRAME_MAX_COUNT - 1
};

void update_page_directory_entry(
    struct PageDirectory *page_dir,
    void *physical_addr, 
    void *virtual_addr, 
    struct PageDirectoryEntryFlag flag
) {
    uint32_t page_index = ((uint32_t) virtual_addr >> 22) & 0x3FF;
    page_dir->table[page_index].flag          = flag;
    page_dir->table[page_index].lower_address = ((uint32_t) physical_addr >> 22) & 0x3FF;
    flush_single_tlb(virtual_addr);
}

void flush_single_tlb(void *virtual_addr) {
    asm volatile("invlpg (%0)" : /* <Empty> */ : "b"(virtual_addr): "memory");
}



/* --- Memory Management --- */
// TODO: Implement
bool paging_allocate_check(uint32_t amount) {
    uint32_t required_frames = (amount + PAGE_FRAME_SIZE - 1) / PAGE_FRAME_SIZE;
    return page_manager_state.free_page_frame_count >= required_frames;
}


bool paging_allocate_user_page_frame(struct PageDirectory *page_dir, void *virtual_addr) {
    uint32_t physical_frame_index = 0;
    bool found = false;
    for (int i = 1; i < PAGE_FRAME_MAX_COUNT; i++) { // Mulai dari 1 karena 0 dipakai kernel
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

    // Siapkan flag untuk user mode
    struct PageDirectoryEntryFlag user_flag = {
        .present_bit       = 1,
        .write_bit         = 1,
        .user_bit          = 1, // Penting: User bit = 1 agar bisa diakses ring 3
        .use_pagesize_4_mb = 1
    };

    // Hitung physical address dari index frame
    void* physical_addr = (void*)(physical_frame_index * PAGE_FRAME_SIZE);

    // Update page directory
    update_page_directory_entry(page_dir, physical_addr, virtual_addr, user_flag);

    return true;
}

bool paging_free_user_page_frame(struct PageDirectory *page_dir, void *virtual_addr) {
    uint32_t page_index = ((uint32_t) virtual_addr >> 22) & 0x3FF;
    
    // Cek apakah page tersebut present
    if (!page_dir->table[page_index].flag.present_bit) {
        return false;
    }

    // Dapatkan physical frame index dari lower_address
    uint32_t physical_frame_index = page_dir->table[page_index].lower_address;

    // Tandai frame sebagai bebas
    page_manager_state.page_frame_map[physical_frame_index] = false;
    page_manager_state.free_page_frame_count++;

    // Kosongkan entry di page directory
    memset(&(page_dir->table[page_index]), 0, sizeof(struct PageDirectoryEntry));
    
    flush_single_tlb(virtual_addr);

    return true;
}

