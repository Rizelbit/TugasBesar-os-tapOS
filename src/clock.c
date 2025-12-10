#include <stdint.h>
#include "header/driver/cmos.h" // Menggunakan struct definition saja

// Definisi ulang Syscall wrapper agar mandiri
void syscall(uint32_t eax, uint32_t ebx, uint32_t ecx, uint32_t edx) {
    __asm__ volatile("mov %0, %%ebx" : : "r"(ebx));
    __asm__ volatile("mov %0, %%ecx" : : "r"(ecx));
    __asm__ volatile("mov %0, %%edx" : : "r"(edx));
    __asm__ volatile("mov %0, %%eax" : : "r"(eax));
    __asm__ volatile("int $0x30");
}

int main(void) {
    struct CMOSMessage current_time;
    char time_str[] = "00:00:00"; 

    while (1) {
        // Syscall 14: Get Time (CMOS)
        // Kernel akan mengisi struct current_time
        syscall(14, (uint32_t)&current_time, 0, 0);

        // Format String (Manual, karena tidak ada sprintf)
        time_str[0] = (current_time.hour / 10) + '0';
        time_str[1] = (current_time.hour % 10) + '0';
        // [2] adalah ':'
        time_str[3] = (current_time.minute / 10) + '0';
        time_str[4] = (current_time.minute % 10) + '0';
        // [5] adalah ':'
        time_str[6] = (current_time.second / 10) + '0';
        time_str[7] = (current_time.second % 10) + '0';

        // Syscall 15: Print String at Location
        // Mencetak di pojok kanan bawah (Baris 24, Kolom 71)
        // Warna: 0xF (Putih)
        syscall(15, (uint32_t)time_str, 24, 71);
        
        // Delay loop sederhana agar tidak membanjiri CPU/Screen
        for (volatile int i = 0; i < 10000000; i++); 
    }
    return 0;
}