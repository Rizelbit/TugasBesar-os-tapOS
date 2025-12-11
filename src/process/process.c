#include "header/process/process.h"
#include "header/cpu/gdt.h"
#include "header/stdlib/string.h"
#include "header/memory/paging.h"
#include "header/driver/disk.h"
#include "header/kernel-entrypoint.h"
#include "header/scheduler/scheduler.h"

struct ProcessControlBlock _process_list[PROCESS_COUNT_MAX];
__attribute__((aligned(16))) uint8_t process_kernel_stacks[PROCESS_COUNT_MAX][KERNEL_PROCESS_STACK_SIZE];

extern struct PageDirectory _paging_kernel_page_directory;
extern int8_t read(struct EXT2DriverRequest request);

#define KERNEL_VIRTUAL_BASE 0xC0000000

static uint32_t get_kernel_pd_phys_addr() {
    return (uint32_t)&_paging_kernel_page_directory - KERNEL_VIRTUAL_BASE;
}

int32_t process_create_user_process(struct ProcessCreateRequest request) {
    int32_t slot = -1;
    for (int i = 0; i < PROCESS_COUNT_MAX; i++) {
        if (_process_list[i].metadata.state == PROCESS_STATE_TERMINATED || 
            _process_list[i].metadata.pid == 0) {
            slot = i;
            break;
        }
    }
    if (slot == -1) return -1;

    struct PageDirectory *caller_pd = paging_get_current_page_directory_addr();
    
    // 1. Copy Argumen ke Buffer Kernel
    char k_argv_buf[16][64]; 
    int k_argc = request.argc;
    if (k_argc > 16) k_argc = 16;

    if (request.executable_path == NULL) return -1;

    char k_exec_name[64];
    memset(k_exec_name, 0, 64);
    int nlen = strlen(request.executable_path);
    if(nlen > 63) nlen = 63;
    memcpy(k_exec_name, request.executable_path, nlen);

    for (int i = 0; i < k_argc; i++) {
        memset(k_argv_buf[i], 0, 64);
        if (request.argv[i] != NULL) {
            int len = strlen(request.argv[i]);
            if (len > 63) len = 63;
            memcpy(k_argv_buf[i], request.argv[i], len);
        }
    }

    // 2. Buat Page Directory Baru
    struct PageDirectory *kernel_pd_phys = (struct PageDirectory*) get_kernel_pd_phys_addr();
    paging_use_page_directory(kernel_pd_phys);

    struct PageDirectory *new_pd_phys = paging_create_new_page_directory();
    if (!new_pd_phys) {
        paging_use_page_directory(caller_pd);
        return -1;
    }

    PageDirectoryEntry temp_flags = {
        .present_bit = 1, .write_bit = 1, .use_pagesize_4_mb = 1,
        .lower_address = ((uint32_t)new_pd_phys >> 22)
    };
    PageDirectoryEntry old_entry = _paging_kernel_page_directory.table[0];
    _paging_kernel_page_directory.table[0] = temp_flags;
    flush_single_tlb((void*)0);

    struct PageDirectory *new_pd_virt = (struct PageDirectory*) 0;

    // Alokasi Stack User & Code
    void* stack_addr = (void*)(0xBFC00000); 
    if (!paging_allocate_user_page_frame(new_pd_virt, stack_addr) || 
        !paging_allocate_user_page_frame(new_pd_virt, (void*)0)) {
        goto cleanup_fail;
    }
    paging_set_page_flags(new_pd_virt, stack_addr, true, true);

    // 3. Load File Executable
    _paging_kernel_page_directory.table[0] = old_entry;
    flush_single_tlb((void*)0);
    
    paging_use_page_directory(new_pd_phys);

    struct EXT2DriverRequest read_req = {
        .buf = (void*)0,
        .name = k_exec_name,
        .name_len = strlen(k_exec_name),
        .parent_inode = 1, // Pastikan root inode benar (biasanya 1 atau 2)
        .buffer_size = 0x100000
    };
    
    if (read(read_req) != 0) {
        paging_use_page_directory(kernel_pd_phys);
        goto cleanup_fail;
    }
    
    // 4. Inject Argumen ke User Stack
    uint32_t esp = 0xC0000000;
    uint32_t argv_ptrs[16];

    for (int i = k_argc - 1; i >= 0; i--) {
        int len = strlen(k_argv_buf[i]) + 1;
        esp -= len;
        memcpy((void*)esp, k_argv_buf[i], len);
        argv_ptrs[i] = esp;
    }
    
    esp -= (esp % 4); // Alignment
    esp -= 4; *(uint32_t*)esp = 0; // Null terminator

    for (int i = k_argc - 1; i >= 0; i--) {
        esp -= 4; *(uint32_t*)esp = argv_ptrs[i];
    }
    uint32_t argv_base = esp;

    esp -= 4; *(uint32_t*)esp = argv_base; // argv
    esp -= 4; *(uint32_t*)esp = k_argc;    // argc
    esp -= 4; *(uint32_t*)esp = 0;         // Fake return address

    // 5. Setup PCB
    paging_use_page_directory(kernel_pd_phys);

    struct ProcessControlBlock *pcb = &_process_list[slot];
    pcb->metadata.pid = slot + 1;
    memcpy(pcb->metadata.name, k_exec_name, 32);
    pcb->metadata.state = PROCESS_STATE_READY;
    
    pcb->memory.page_frame_used_count = 2;
    pcb->memory.virtual_addr_used[0] = (void*)0;
    pcb->memory.virtual_addr_used[1] = stack_addr;

    memset(&pcb->context, 0, sizeof(struct Context));
    pcb->context.cs = GDT_KERNEL_CODE_SEGMENT_SELECTOR;
    pcb->context.ss0 = GDT_KERNEL_DATA_SEGMENT_SELECTOR;
    pcb->context.page_directory_virtual_addr = new_pd_phys;
    pcb->context.eflags = CPU_EFLAGS_BASE_FLAG | CPU_EFLAGS_FLAG_INTERRUPT_ENABLE;
    pcb->context.eip = (uint32_t) kernel_execute_user_program;
    
    // --- DISINI PERBAIKAN STACK KERNEL ---
    uint32_t *kstack = (uint32_t*) (process_kernel_stacks[slot] + KERNEL_PROCESS_STACK_SIZE);
    
    // Menyusun stack agar kernel_execute_user_program bisa mengambil argumennya
    kstack--; *kstack = esp;         // [ESP+8] User Stack Pointer
    kstack--; *kstack = (uint32_t)0; // [ESP+4] User Entry Point (0x0)
    kstack--; *kstack = 0;           // [ESP+0] Dummy Return Address
    
    pcb->context.esp = (uint32_t) kstack;
    // -------------------------------------

    paging_use_page_directory(caller_pd);
    return pcb->metadata.pid;

cleanup_fail:
    _paging_kernel_page_directory.table[0] = old_entry;
    flush_single_tlb((void*)0);
    paging_use_page_directory(caller_pd);
    paging_free_page_directory(new_pd_phys);
    return -1;
}

bool process_destroy(uint32_t pid) {
    if (pid == 0 || pid > PROCESS_COUNT_MAX) return false;
    struct ProcessControlBlock *pcb = &_process_list[pid-1];
    if (pcb->metadata.state == PROCESS_STATE_TERMINATED) return false;
    
    struct PageDirectory *current_pd = paging_get_current_page_directory_addr();
    struct PageDirectory *kernel_pd_phys = (struct PageDirectory*) get_kernel_pd_phys_addr();
    
    paging_use_page_directory(kernel_pd_phys);

    PageDirectoryEntry temp_flags = {
        .present_bit = 1, .write_bit = 1, .use_pagesize_4_mb = 1,
        .lower_address = ((uint32_t)pcb->context.page_directory_virtual_addr >> 22)
    };
    
    PageDirectoryEntry old_entry = _paging_kernel_page_directory.table[0];
    
    _paging_kernel_page_directory.table[0] = temp_flags;
    flush_single_tlb((void*)0);

    struct PageDirectory *victim_pd_virt = (struct PageDirectory*) 0;

    for (uint32_t i = 0; i < pcb->memory.page_frame_used_count; i++) {
        void *virt_addr = pcb->memory.virtual_addr_used[i];
        
        paging_free_user_page_frame(victim_pd_virt, virt_addr);
    }
    _paging_kernel_page_directory.table[0] = old_entry;
    flush_single_tlb((void*)0);

    paging_free_page_directory(pcb->context.page_directory_virtual_addr);

    pcb->metadata.state = PROCESS_STATE_TERMINATED;
    pcb->memory.page_frame_used_count = 0;
    
    if (current_pd != pcb->context.page_directory_virtual_addr) {
        paging_use_page_directory(current_pd);
    }

    return true;
}

struct ProcessControlBlock* process_get(uint32_t pid) {
    if (pid == 0 || pid > PROCESS_COUNT_MAX) return NULL;
    return &_process_list[pid-1];
}