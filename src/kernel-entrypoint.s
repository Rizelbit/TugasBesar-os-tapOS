global loader                        ; the entry symbol for ELF
global load_gdt                      ; load GDT table
global set_tss_register              ; set tss register to GDT entry
extern kernel_setup                  ; kernel C entrypoint
extern _paging_kernel_page_directory ; kernel page directory
global kernel_execute_user_program ; execute initial user program from kernel

KERNEL_VIRTUAL_BASE equ 0xC0000000    ; kernel virtual memory
KERNEL_STACK_SIZE   equ 2097152       ; size of stack in bytes
MAGIC_NUMBER        equ 0x1BADB002    ; define the magic number constant
FLAGS               equ 0x0           ; multiboot flags
CHECKSUM            equ -MAGIC_NUMBER ; calculate the checksum (magic number + checksum + flags == 0)

; PERBAIKAN: Menambahkan section ini untuk memperbaiki warning linker
section .note.GNU-stack noalloc noexec nowrite progbits

section .bss
align 4                    ; align at 4 bytes
kernel_stack:              ; label points to beginning of memory
    resb KERNEL_STACK_SIZE ; reserve stack for the kernel


section .multiboot  ; GRUB multiboot header
align 4             ; the code must be 4 byte aligned
    dd MAGIC_NUMBER ; write the magic number to the machine code,
    dd FLAGS        ; the flags,
    dd CHECKSUM     ; PERBAIKAN: diubah dari CHEKSUM ke CHECKSUM (C)


; start of the text (code) section
section .setup.text 
loader equ (loader_entrypoint - KERNEL_VIRTUAL_BASE)
loader_entrypoint:         ; the loader label (defined as entry point in linker script)
    ; Set CR3 (CPU page register)
    mov eax, _paging_kernel_page_directory - KERNEL_VIRTUAL_BASE
    mov cr3, eax

    ; Use 4 MB paging
    mov eax, cr4
    or  eax, 0x00000010    ; PSE (4 MB paging)
    mov cr4, eax

    ; Enable paging
    mov eax, cr0
    or  eax, 0x80000000    ; PG flag
    mov cr0, eax

    ; Jump into higher half first, cannot use C because call stack is still not working
    lea eax, [loader_virtual]
    jmp eax

loader_virtual:
    ; PERBAIKAN: Urutan ini penting untuk mencegah Triple Fault
    ; 1. Pindahkan Stack Pointer (ESP) ke higher half
    mov esp, kernel_stack + KERNEL_STACK_SIZE ; Setup stack register to proper location
    
    ; 2. Panggil kernel_setup() untuk menginisialisasi IDT
    call kernel_setup

    ; 3. Baru hapus identity mapping setelah IDT siap
    mov dword [_paging_kernel_page_directory], 0
    invlpg [0]                                ; Delete identity mapping and invalidate TLB cache for first page
.loop:
    jmp .loop                                 ; loop forever


section .text
; More details: https://en.wikibooks.org/wiki/X86_Assembly/Protected_Mode
load_gdt:
    cli
    mov  eax, [esp+4]
    lgdt [eax] ; Load GDT from GDTDescriptor, eax at this line will point GDTR location
    
    ; Set bit-0 (Protection Enable bit-flag) in Control Register 0 (CR0)
    mov  eax, cr0
    or   eax, 1
    mov  cr0, eax

    ; Far jump to update cs register
    jmp 0x8:flush_cs
flush_cs:
    ; Update all segment register
    mov ax, 10h
    mov ss, ax
    mov ds, ax
    mov es, ax
    ret


set_tss_register:
    mov ax, 0x28 | 0 ; GDT TSS Selector, ring 0
    ltr ax
    ret

; --- Implementasi yang hilang ---
;
kernel_execute_user_program:
    ; Asumsi stack saat pemanggilan:
    ; [esp+4] -> virtual_addr (argumen pertama)

    ; 1. Set data segments ke GDT_USER_DATA_SELECTOR (0x20) + 3 (RPL 3)
    mov ax, 0x20 | 0x3
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
  
    ; 2. Siapkan stack untuk iret
    ; [esp] -> eip
    ; [esp+4] -> cs
    ; [esp+8] -> eflags
    ; [esp+12] -> esp_user
    ; [esp+16] -> ss_user
    
    mov ecx, [esp+4] ; Simpan virtual_addr (calon eip)
    
    ; Dorong SS user (0x20 | 0x3)
    mov eax, 0x20 | 0x3
    push eax 
    
    ; --- PERUBAHAN DI SINI ---
    ; Dorong ESP user. 
    ; Ganti dari 0x400000 - 4 menjadi 0xC0000000 - 4
    ; Ini sesuai dengan layout memori User Space yang berakhir di 0xC0000000
    mov eax, 0xC0000000 - 4 
    push eax
    ; -------------------------
    
    ; Dorong EFLAGS (Nyalakan interrupt)
    pushf
    pop eax
    or eax, 0x200 ; Set IF (Interrupt Flag)
    push eax
    
    ; Dorong CS user (0x18 | 0x3)
    mov eax, 0x18 | 0x3
    push eax
    
    ; Dorong EIP user (virtual_addr)
    push ecx 
 
    ; Lompat ke Ring 3
    iret