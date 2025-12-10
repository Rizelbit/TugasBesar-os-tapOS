global _start
extern main

section .text
_start:
    ; Stack layout dari process_create_user_process:
    ; [esp]     -> Return Address (0)
    ; [esp+4]   -> argc
    ; [esp+8]   -> argv (pointer to array of strings)

    ; Call main(argc, argv)
    push dword [esp+8] ; argv
    push dword [esp+8] ; argc (offset +4 karena push sebelumnya)
    call main
    
    ; Exit syscall
    mov ebx, eax    ; Return value main -> Exit code
    mov eax, 10     ; Syscall Exit
    int 0x30

.hang:
    jmp .hang