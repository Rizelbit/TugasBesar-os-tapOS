#include "header/process/process.h"
#include "header/cpu/gdt.h"
#include "header/stdlib/string.h"
#include "header/memory/paging.h"
#include "header/driver/disk.h"

struct ProcessControlBlock _process_list[PROCESS_COUNT_MAX];

extern struct PageDirectory _paging_kernel_page_directory;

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

    // 1. Buat Page Directory Baru (Returns Physical Address)
    struct PageDirectory *new_pd_phys = paging_create_new_page_directory();
    if (new_pd_phys == NULL) return -1;

    // 2. Mapping Sementara Physical PD ke Virtual 0 di Kernel PD
    // Agar kita bisa mengedit isi new_pd_phys
    struct PageDirectoryEntry temp_flags = {
        .present_bit = 1,
        .write_bit = 1,
        .use_pagesize_4_mb = 1,
        .lower_address = ((uint32_t)new_pd_phys >> 22)
    };
    struct PageDirectoryEntry old_entry = _paging_kernel_page_directory.table[0];
    
    _paging_kernel_page_directory.table[0] = temp_flags;
    flush_single_tlb((void*)0);

    // new_pd_virt sekarang menunjuk ke Page Directory yang baru kita buat
    struct PageDirectory *new_pd_virt = (struct PageDirectory*) 0;

    // 3. Alokasikan memori untuk executable di Virtual 0 (relatif terhadap PD baru)
    if (!paging_allocate_user_page_frame(new_pd_virt, (void*)0)) {
        // Restore & Fail
        _paging_kernel_page_directory.table[0] = old_entry;
        flush_single_tlb((void*)0);
        paging_free_page_directory(new_pd_phys);
        return -1;
    }
    
    // Set writable agar kernel bisa copy file
    paging_set_page_flags(new_pd_virt, (void*)0, false, true); 

    // 4. Alokasikan Stack User (0xBFC00000)
    void* stack_frame_addr = (void*)(0xBFC00000);
    paging_allocate_user_page_frame(new_pd_virt, stack_frame_addr);
    paging_set_page_flags(new_pd_virt, stack_frame_addr, true, true);

    // 5. Restore Mapping Kernel PD (Kembalikan identity map 0-4MB)
    // Kita selesai mengedit struktur PD baru.
    _paging_kernel_page_directory.table[0] = old_entry;
    flush_single_tlb((void*)0);

    // 6. Switch CR3 ke PD Baru untuk Loading File
    // Saat ini Virtual 0 di PD Baru sudah teralokasi (langkah 3).
    struct PageDirectory *prev_pd = paging_get_current_page_directory_addr();
    paging_use_page_directory(new_pd_phys);

    // 7. Load Executable
    request.buf = (void*)0; 
    int8_t ret = read(request);
    
    // Kembalikan CR3 ke Kernel
    paging_use_page_directory(prev_pd);

    if (ret != 0) {
        paging_free_page_directory(new_pd_phys);
        return -1;
    }

    // 8. Finalisasi Flag Page (Harus map sementara lagi untuk edit)
    _paging_kernel_page_directory.table[0] = temp_flags;
    flush_single_tlb((void*)0);
    
    // Set executable segment jadi User + ReadOnly (atau RW tergantung kebutuhan)
    paging_set_page_flags(new_pd_virt, (void*)0, true, true); 
    
    // Restore Mapping lagi
    _paging_kernel_page_directory.table[0] = old_entry;
    flush_single_tlb((void*)0);

    // 9. Setup PCB
    struct ProcessControlBlock *pcb = &_process_list[free_slot_index];
    pcb->metadata.pid = free_slot_index + 1;
    memcpy(pcb->metadata.name, request.name, request.name_len);
    pcb->metadata.name[request.name_len] = '\0';
    pcb->metadata.state = PROCESS_STATE_READY;

    pcb->memory.page_frame_used_count = 2;
    pcb->memory.virtual_addr_used[0] = (void*)0;
    pcb->memory.virtual_addr_used[1] = stack_frame_addr;

    pcb->context.page_directory_virtual_addr = new_pd_phys;
    pcb->context.eip = 0x00000000; 
    pcb->context.cs  = GDT_USER_CODE_SEGMENT_SELECTOR | 3;
    pcb->context.ss0 = GDT_USER_DATA_SEGMENT_SELECTOR | 3;
    pcb->context.esp0 = 0xC0000000 - 4; 
    pcb->context.eflags = CPU_EFLAGS_BASE_FLAG | CPU_EFLAGS_FLAG_INTERRUPT_ENABLE;

    return pcb->metadata.pid;
}