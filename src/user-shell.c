#include <stdint.h>

int main(void) {
    // Masukkan nilai 0xDEADBEEF ke register eax
    __asm__ volatile("mov %0, %%eax" : /* <Empty> */ : "r"(0xDEADBEEF));
    
    // Loop sederhana untuk menandakan program user berjalan
    while(1); 

    return 0;
}