#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "header/stdlib/string.h"
#include "header/memory/paging.h"

__attribute__((aligned(0x1000), section(".page_directory")))
struct PageDirectory _paging_kernel_page_directory = {
    .table = {
        [0] = {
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
        [0x301] = { // Higher-half 0xC0400000 -> 0x400000
            .present_bit       = 1,
            .write_bit         = 1,
            .use_pagesize_4_mb = 1,
            .lower_address     = 1,
        },
    }
};

static struct PageManagerState page_manager_state = {
    .page_frame_map = {
        [0]                            = true,
        [1]                            = true,
        [2 ... PAGE_FRAME_MAX_COUNT-1] = false
    },
    .free_page_frame_count = PAGE_FRAME_MAX_COUNT - 2
};

void update_page_directory_entry(
    struct PageDirectory *page_dir,
    void *physical_addr, 
    void *virtual_addr, 
    PageDirectoryEntry flag_struct
) {
    uint32_t page_index = ((uint32_t) virtual_addr >> 22) & 0x3FF;
    page_dir->table[page_index] = flag_struct;
    page_dir->table[page_index].lower_address = ((uint32_t) physical_addr >> 22) & 0x3FF;
    flush_single_tlb(virtual_addr);
}

void flush_single_tlb(void *virtual_addr) {
    asm volatile("invlpg (%0)" : /* <Empty> */ : "b"(virtual_addr): "memory");
}

bool paging_allocate_check(uint32_t amount) {
    uint32_t required_frames = (amount + PAGE_FRAME_SIZE - 1) / PAGE_FRAME_SIZE;
    return page_manager_state.free_page_frame_count >= required_frames;
}

bool paging_allocate_user_page_frame(struct PageDirectory *page_dir, void *virtual_addr) {
    uint32_t physical_frame_index = 0;
    bool found = false;
    for (int i = 1; i < PAGE_FRAME_MAX_COUNT; i++) {
        if (!page_manager_state.page_frame_map[i]) {
            physical_frame_index = i;
            found = true;
            break;
        }
    }

    if (!found) return false;

    page_manager_state.page_frame_map[physical_frame_index] = true;
    page_manager_state.free_page_frame_count--;

    PageDirectoryEntry user_flag = {
        .present_bit       = 1,
        .write_bit         = 1,
        .user_bit          = 1,
        .use_pagesize_4_mb = 1,
        .lower_address     = 0 // Akan diisi update_page_directory_entry
    };

    void* physical_addr = (void*)(physical_frame_index * PAGE_FRAME_SIZE);
    update_page_directory_entry(page_dir, physical_addr, virtual_addr, user_flag);

    return true;
}

bool paging_free_user_page_frame(struct PageDirectory *page_dir, void *virtual_addr) {
    uint32_t page_index = ((uint32_t) virtual_addr >> 22) & 0x3FF;
    if (!page_dir->table[page_index].present_bit) return false;

    uint32_t physical_frame_index = page_dir->table[page_index].lower_address;
    if (physical_frame_index > 1 && physical_frame_index < PAGE_FRAME_MAX_COUNT) {
        page_manager_state.page_frame_map[physical_frame_index] = false;
        page_manager_state.free_page_frame_count++;
    }

    page_dir->table[page_index].raw = 0;
    flush_single_tlb(virtual_addr);
    return true;
}

void paging_set_page_flags(struct PageDirectory *page_dir, void *virtual_addr, bool user_bit, bool write_bit) {
    uint32_t page_index = ((uint32_t) virtual_addr >> 22) & 0x3FF;
    if (page_dir->table[page_index].present_bit) {
        page_dir->table[page_index].user_bit = user_bit ? 1 : 0;
        page_dir->table[page_index].write_bit = write_bit ? 1 : 0;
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

    void* phys_addr = (void*)(physical_frame_index * PAGE_FRAME_SIZE);

    PageDirectoryEntry flags = {
        .present_bit = 1,
        .write_bit   = 1,
        .use_pagesize_4_mb = 1,
        .lower_address = physical_frame_index 
    };
    
    PageDirectoryEntry old_entry = _paging_kernel_page_directory.table[0];
    
    _paging_kernel_page_directory.table[0] = flags;
    flush_single_tlb((void*)0);

    struct PageDirectory* new_pd_virt = (struct PageDirectory*) 0;
    memset(new_pd_virt, 0, sizeof(struct PageDirectory));

    // Copy Kernel Higher Half (0x300 - 1024)
    for (unsigned int i = 0x300; i < 1024; i++) {
        new_pd_virt->table[i] = _paging_kernel_page_directory.table[i];
    }

    _paging_kernel_page_directory.table[0] = old_entry;
    flush_single_tlb((void*)0);

    return (struct PageDirectory*) phys_addr;
}

bool paging_free_page_directory(struct PageDirectory *page_dir) {
    uint32_t phys_addr = (uint32_t)page_dir;
    uint32_t frame_index = phys_addr / PAGE_FRAME_SIZE;

    if (frame_index > 1 && frame_index < PAGE_FRAME_MAX_COUNT) {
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