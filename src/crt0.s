global _start
extern main

section .crt0
_start:
    ; (Nantinya, di sini kita akan setup stack, argc, argv)
    
    call main
    
    ; TODO: Panggil syscall exit
    
    ; Jika main return, loop selamanya
.hang:
    jmp .hang