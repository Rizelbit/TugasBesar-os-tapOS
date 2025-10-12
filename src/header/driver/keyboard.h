#ifndef _KEYBOARD_H
#define _KEYBOARD_H

#include <stdint.h>
#include <stdbool.h>
#include "../stdlib/string.h"

#define KEYBOARD_DATA_PORT 0x60
#define KEYBOARD_BUFFER_SIZE 256

// Scancode untuk tombol modifier
#define SCANCODE_LSHIFT_PRESSED  0x2A
#define SCANCODE_LSHIFT_RELEASED 0xAA
#define SCANCODE_RSHIFT_PRESSED  0x36
#define SCANCODE_RSHIFT_RELEASED 0xB6
#define SCANCODE_CTRL_PRESSED    0x1D
#define SCANCODE_CTRL_RELEASED   0x9D

/**
 * KeyboardDriverState - Menyimpan semua state driver keyboard.
 *
 * @param lshift_pressed     True jika tombol shift kiri sedang ditekan
 * @param rshift_pressed     True jika tombol shift kanan sedang ditekan
 * @param ctrl_pressed       True jika tombol ctrl sedang ditekan
 * @param keyboard_input_on  Indikator apakah ISR keyboard aktif
 * @param buffer             Buffer untuk menyimpan input keyboard dalam ASCII
 * @param read_index         Indeks untuk membaca dari buffer
 * @param write_index        Indeks untuk menulis ke buffer
 */
struct KeyboardDriverState {
    bool lshift_pressed;
    bool rshift_pressed;
    bool ctrl_pressed;
    bool keyboard_input_on;
    char buffer[KEYBOARD_BUFFER_SIZE];
    uint16_t read_index;
    uint16_t write_index;
} __attribute__((packed));


/* -- Driver Interfaces -- */

// Mengaktifkan ISR keyboard / mulai menerima input
void keyboard_state_activate(void);

// Menonaktifkan ISR keyboard
void keyboard_state_deactivate(void);

// Mengambil satu karakter dari buffer dan menghapusnya
void get_keyboard_buffer(char *buf);

/* -- Keyboard Interrupt Service Routine -- */

/**
 * Menangani interupsi keyboard & memproses scancode menjadi karakter ASCII.
 */
void keyboard_isr(void);

#endif