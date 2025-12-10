#include "header/process/process.h"
#include "header/cpu/gdt.h"
#include "header/stdlib/string.h"
#include "header/memory/paging.h"
#include "header/driver/disk.h"
#include "header/kernel-entrypoint.h"
#include "header/scheduler/scheduler.h"

struct ProcessControlBlock _process_list[PROCESS_COUNT_MAX];

// Stack Kernel - Aligned 16 byte
__attribute__((aligned(16))) uint8_t process_kernel_stacks[PROCESS_COUNT_MAX][KERNEL_PROCESS_STACK_SIZE];

extern struct PageDirectory _paging_kernel_page_directory;

#define KERNEL_VIRTUAL_BASE 0xC0000000

// Helper untuk mendapatkan alamat fisik dari Page Directory Kernel
static uint32_t get_kernel_pd_phys_addr() {
    return (uint32_t)&_paging_kernel_page_directory - KERNEL_VIRTUAL_BASE;
}

int32_t process_create_user_process(struct EXT2DriverRequest request) {
    int32_t free_slot_index = -1;
    for (int i = 0; i < PROCESS_COUNT_MAX; i++) {
        if (_process_list[i].metadata.state == PROCESS_STATE_TERMINATED || 
            _process_list[i].metadata.pid == 0) {
            free_slot_index = i;
            break;
        }
    }
    if (free_slot_index == -1) return -1;

    // Simpan PD saat ini (User PD milik caller)
    struct PageDirectory *previous_pd = paging_get_current_page_directory_addr();
    
    // Copy nama file ke buffer lokal di Stack Kernel
    // (Karena pointer request.name menunjuk ke memori User, yang tidak bisa dibaca setelah kita switch ke Kernel PD)
    char filename_buffer[64]; 
    memset(filename_buffer, 0, 64);
    if (request.name != NULL && request.name_len < 64) {
        memcpy(filename_buffer, request.name, request.name_len);
    }
    request.name = filename_buffer; // Update pointer request untuk menggunakan buffer kernel

    // Switch ke Kernel PD untuk operasi alokasi & mapping yang aman
    struct PageDirectory *kernel_pd_phys = (struct PageDirectory*) get_kernel_pd_phys_addr();
    paging_use_page_directory(kernel_pd_phys);

    struct PageDirectory *new_pd_phys = paging_create_new_page_directory();
    if (new_pd_phys == NULL) {
        paging_use_page_directory(previous_pd);
        return -1;
    }

    // Map New PD ke Virtual 0x0 sementara di Kernel PD
    PageDirectoryEntry temp_flags = {
        .present_bit = 1, .write_bit = 1, .use_pagesize_4_mb = 1,
        .lower_address = ((uint32_t)new_pd_phys >> 22)
    };
    PageDirectoryEntry old_entry = _paging_kernel_page_directory.table[0];
    _paging_kernel_page_directory.table[0] = temp_flags;
    flush_single_tlb((void*)0);

    struct PageDirectory *new_pd_virt = (struct PageDirectory*) 0;

    // Alokasi User Code di Virtual 0x0 milik New PD
    if (!paging_allocate_user_page_frame(new_pd_virt, (void*)0)) {
        _paging_kernel_page_directory.table[0] = old_entry;
        flush_single_tlb((void*)0);
        paging_free_page_directory(new_pd_phys);
        paging_use_page_directory(previous_pd);
        return -1;
    }
    // Biarkan writeable dulu untuk load file

    // Alokasi User Stack
    void* stack_frame_addr = (void*)(0xBFC00000);
    paging_allocate_user_page_frame(new_pd_virt, stack_frame_addr);
    paging_set_page_flags(new_pd_virt, stack_frame_addr, true, true);

    // Restore mapping Kernel PD sebelum switch context
    _paging_kernel_page_directory.table[0] = old_entry;
    flush_single_tlb((void*)0);

    // Switch ke New PD (User PD Baru) untuk Load File
    // Di sini Virtual 0x0 sudah terpetakan ke frame user code
    paging_use_page_directory(new_pd_phys);

    request.buf = (void*)0; // Load ke Virtual 0x0
    int8_t ret = read(request);
    
    // Switch balik ke Kernel PD untuk cleanup flag & setup PCB
    paging_use_page_directory(kernel_pd_phys);

    if (ret != 0) {
        paging_free_page_directory(new_pd_phys);
        paging_use_page_directory(previous_pd);
        return -1;
    }

    // Ubah flag user code menjadi Read-Only/Exec (optional)
    // Map ulang sementara
    _paging_kernel_page_directory.table[0] = temp_flags;
    flush_single_tlb((void*)0);
    paging_set_page_flags(new_pd_virt, (void*)0, true, true); // User=1, Write=1 (biar aman dulu)
    _paging_kernel_page_directory.table[0] = old_entry;
    flush_single_tlb((void*)0);

    // Setup PCB
    struct ProcessControlBlock *pcb = &_process_list[free_slot_index];
    pcb->metadata.pid = free_slot_index + 1;
    memcpy(pcb->metadata.name, request.name, request.name_len);
    pcb->metadata.name[request.name_len] = '\0';
    pcb->metadata.state = PROCESS_STATE_READY;

    pcb->memory.page_frame_used_count = 2;
    pcb->memory.virtual_addr_used[0] = (void*)0;
    pcb->memory.virtual_addr_used[1] = stack_frame_addr;

    memset(&pcb->context, 0, sizeof(struct Context));
    pcb->context.cs = GDT_KERNEL_CODE_SEGMENT_SELECTOR; 
    pcb->context.ss0 = GDT_KERNEL_DATA_SEGMENT_SELECTOR;
    pcb->context.page_directory_virtual_addr = new_pd_phys;
    pcb->context.eflags = CPU_EFLAGS_BASE_FLAG | CPU_EFLAGS_FLAG_INTERRUPT_ENABLE;
    pcb->context.eip = (uint32_t) kernel_execute_user_program;

    // Setup Kernel Stack
    uint32_t *stack_top = (uint32_t*) (process_kernel_stacks[free_slot_index] + KERNEL_PROCESS_STACK_SIZE);
    stack_top--; *stack_top = 0; 
    stack_top--; *stack_top = 0; 
    pcb->context.esp = (uint32_t) stack_top;

    // Kembalikan CR3 ke caller (User PD sebelumnya)
    paging_use_page_directory(previous_pd);

    return pcb->metadata.pid;
}

struct ProcessControlBlock* process_get(uint32_t pid) {
    if (pid == 0 || pid > PROCESS_COUNT_MAX) return NULL;
    return &_process_list[pid - 1];
}

bool process_destroy(uint32_t pid) {
    if (pid == 0 || pid > PROCESS_COUNT_MAX) return false;
    struct ProcessControlBlock *pcb = &_process_list[pid - 1];
    if (pcb->metadata.state == PROCESS_STATE_TERMINATED) return false;

    // Switch ke Kernel PD untuk operasi free agar aman
    struct PageDirectory *previous_pd = paging_get_current_page_directory_addr();
    struct PageDirectory *kernel_pd_phys = (struct PageDirectory*) get_kernel_pd_phys_addr();
    paging_use_page_directory(kernel_pd_phys);

    // Map PD process ke 0x0
    PageDirectoryEntry temp_flags = {
        .present_bit = 1, .write_bit = 1, .use_pagesize_4_mb = 1,
        .lower_address = ((uint32_t)pcb->context.page_directory_virtual_addr >> 22)
    };
    PageDirectoryEntry old_entry = _paging_kernel_page_directory.table[0];
    _paging_kernel_page_directory.table[0] = temp_flags;
    flush_single_tlb((void*)0);
    
    struct PageDirectory *pd_virt = (struct PageDirectory*) 0;

    // Free frames
    for (uint32_t i = 0; i < pcb->memory.page_frame_used_count; i++) {
        void* virtual_addr = pcb->memory.virtual_addr_used[i];
        paging_free_user_page_frame(pd_virt, virtual_addr);
    }
    
    // Restore mapping
    _paging_kernel_page_directory.table[0] = old_entry;
    flush_single_tlb((void*)0);

    // Free PD itself
    paging_free_page_directory(pcb->context.page_directory_virtual_addr);
    
    pcb->metadata.state = PROCESS_STATE_TERMINATED;
    pcb->memory.page_frame_used_count = 0;
    
    if (previous_pd != pcb->context.page_directory_virtual_addr) {
        paging_use_page_directory(previous_pd);
    }

    return true;
}