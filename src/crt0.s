global _start
extern main

section .text
_start:
    ; Panggil fungsi main()
    call main
    
    ; Simpan return value main (eax) ke ebx sebagai argumen exit code
    mov ebx, eax
    
    ; Panggil Syscall Exit (Service 10)
    mov eax, 10
    int 0x30

.hang:
    jmp .hang