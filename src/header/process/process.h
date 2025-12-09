#ifndef _PROCESS_H
#define _PROCESS_H

#include <stdint.h>
#include <stdbool.h>
#include "header/cpu/interrupt.h"
#include "header/memory/paging.h"
#include "header/filesystem/ext2.h"

#define PROCESS_NAME_LENGTH_MAX 32
#define PROCESS_PAGE_FRAME_COUNT_MAX 8
#define PROCESS_COUNT_MAX 16

#define CPU_EFLAGS_BASE_FLAG               0x2
#define CPU_EFLAGS_FLAG_INTERRUPT_ENABLE   0x200

// Process State (4.1.2.2)
typedef enum PROCESS_STATE {
    PROCESS_STATE_READY,
    PROCESS_STATE_RUNNING,
    PROCESS_STATE_BLOCKED,
    PROCESS_STATE_TERMINATED
} PROCESS_STATE;

/**
 * Process Context (4.1.2.1)
 */
struct Context {
    // CPU Register (sesuai pushad)
    uint32_t edi;
    uint32_t esi;
    uint32_t ebp;
    uint32_t esp;
    uint32_t ebx;
    uint32_t edx;
    uint32_t ecx;
    uint32_t eax;

    // Segment & Flags (sesuai iret stack)
    uint32_t eip;
    uint32_t cs;
    uint32_t eflags;
    uint32_t esp0;
    uint32_t ss0;

    // Memory
    struct PageDirectory *page_directory_virtual_addr;
};

/**
 * Process Control Block (4.1.2.3)
 */
struct ProcessControlBlock {
    struct {
        uint32_t pid;
        char     name[PROCESS_NAME_LENGTH_MAX];
        PROCESS_STATE state;
    } metadata;

    struct Context context;

    struct {
        void     *virtual_addr_used[PROCESS_PAGE_FRAME_COUNT_MAX];
        uint32_t page_frame_used_count;
    } memory;
};

extern struct ProcessControlBlock _process_list[PROCESS_COUNT_MAX];

int32_t process_create_user_process(struct EXT2DriverRequest request);

#endif