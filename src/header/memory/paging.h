#ifndef _PAGING_H
#define _PAGING_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

// Note: MB often referring to MiB in context of memory management
#define SYSTEM_MEMORY_MB     128

#define PAGE_ENTRY_COUNT     1024
// Page Frame (PF) Size: (1 << 22) B = 4*1024*1024 B = 4 MiB
#define PAGE_FRAME_SIZE      (1 << (2 + 10 + 10))
// Maximum usable page frame. Default count: 128 / 4 = 32 page frame
#define PAGE_FRAME_MAX_COUNT ((SYSTEM_MEMORY_MB << 20) / PAGE_FRAME_SIZE)

#define PAGING_DIRECTORY_TABLE_MAX_COUNT 32

// Operating system page directory, using page size PAGE_FRAME_SIZE (4 MiB)
extern struct PageDirectory _paging_kernel_page_directory;


/**
 * PERBAIKAN: Page Directory Entry Flag dan Entry digabung menjadi 
 * satu struct 32-bit (4-byte) yang utuh untuk menghindari masalah alignment C.
 * Ini adalah layout yang benar untuk 4MB PDE sesuai Intel Manual.
 */
struct PageDirectoryEntry {
    uint32_t present_bit        : 1;  // 0
    uint32_t write_bit          : 1;  // 1
    uint32_t user_bit           : 1;  // 2
    uint32_t write_through      : 1;  // 3
    uint32_t cache_disable      : 1;  // 4
    uint32_t accessed           : 1;  // 5
    uint32_t dirty_bit          : 1;  // 6 (digunakan sebagai 'dirty' di header Anda)
    uint32_t use_pagesize_4_mb  : 1;  // 7 (Must be 1 for 4MiB)
    uint32_t global_page        : 1;  // 8 (G)
    uint32_t avail              : 3;  // 9-11 (Available/avail di header Anda)
    uint32_t pat                : 1;  // 12
    uint32_t reserved_high      : 9;  // 13-21 (Reserved)
    uint32_t lower_address      : 10; // 22-31 (PhysAddr[31:22])
} __attribute__((packed));

/**
 * Page Directory, contain array of PageDirectoryEntry.
 * Warning: Address must be aligned in 4 KB
 */
struct PageDirectory {
    struct PageDirectoryEntry table[PAGE_ENTRY_COUNT];
} __attribute__((packed, aligned(0x1000)));

/**
 * Containing page manager states.
 */
struct PageManagerState {
    bool     page_frame_map[PAGE_FRAME_MAX_COUNT];
    uint32_t free_page_frame_count;
} __attribute__((packed));


/**
 * Edit page directory with respective parameter
 * PERBAIKAN: Parameter flag sekarang adalah bagian dari struct PageDirectoryEntry
 */
void update_page_directory_entry(
    struct PageDirectory *page_dir,
    void *physical_addr, 
    void *virtual_addr, 
    struct PageDirectoryEntry flag_struct // Menggunakan struct yang baru
);

/**
 * Invalidate page that contain virtual address in parameter
 */
void flush_single_tlb(void *virtual_addr);


/* --- Memory Management --- */
/**
 * Check whether a certain amount of physical memory is available
 */
bool paging_allocate_check(uint32_t amount);

/**
 * Allocate single user page frame in page directory
 */
bool paging_allocate_user_page_frame(struct PageDirectory *page_dir, void *virtual_addr);

/**
 * Deallocate single user page frame in page directory
 */
bool paging_free_user_page_frame(struct PageDirectory *page_dir, void *virtual_addr);

/**
 * @brief Mengubah flag dari entri page directory yang ada
 * * @param page_dir     Page directory untuk dimodifikasi
 * @param virtual_addr Alamat virtual yang flag-nya akan diubah
 * @param user_bit     Nilai baru untuk user_bit
 * @param write_bit    Nilai baru untuk write_bit
 */
void paging_set_page_flags(
    struct PageDirectory *page_dir, 
    void *virtual_addr, 
    bool user_bit, 
    bool write_bit
);

struct PageDirectory* paging_create_new_page_directory(void);
bool paging_free_page_directory(struct PageDirectory *page_dir);
struct PageDirectory* paging_get_current_page_directory_addr(void);
void paging_use_page_directory(struct PageDirectory *page_dir_virtual_addr);

#endif