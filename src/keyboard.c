#include "header/driver/keyboard.h"
#include "header/cpu/portio.h"

// Peta konversi Scancode Set 1 ke ASCII (tanpa Shift)
const char keyboard_scancode_1_to_ascii_map[128] = {
    0,   27,  '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0,   'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0,   '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
    '*', 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, '7', '8', '9', '-', '4', '5', '6', '+', '1', '2', '3', '0', '.'
};

// Peta konversi Scancode Set 1 ke ASCII (dengan Shift)
const char keyboard_scancode_1_to_ascii_map_shifted[128] = {
    0,   27,  '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0,   'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
    0,   '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
    '*', 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, '7', '8', '9', '-', '4', '5', '6', '+', '1', '2', '3', '0', '.'
};


// State global untuk driver keyboard
static struct KeyboardDriverState keyboard_state = {
    .lshift_pressed = false,
    .rshift_pressed = false,
    .ctrl_pressed = false,
    .keyboard_input_on = false,
    .buffer = {0},
    .read_index = 0,
    .write_index = 0,
};


void keyboard_isr(void) {
    uint8_t scancode = in(KEYBOARD_DATA_PORT);

    if (keyboard_state.keyboard_input_on) {
        switch (scancode) {
            case SCANCODE_LSHIFT_PRESSED:
                keyboard_state.lshift_pressed = true;
                break;
            case SCANCODE_LSHIFT_RELEASED:
                keyboard_state.lshift_pressed = false;
                break;
            case SCANCODE_RSHIFT_PRESSED:
                keyboard_state.rshift_pressed = true;
                break;
            case SCANCODE_RSHIFT_RELEASED:
                keyboard_state.rshift_pressed = false;
                break;
            case SCANCODE_CTRL_PRESSED:
                keyboard_state.ctrl_pressed = true;
                break;
            case SCANCODE_CTRL_RELEASED:
                keyboard_state.ctrl_pressed = false;
                break;
            default:
                // Proses hanya 'make code' (key press), abaikan 'break code' (key release)
                if (scancode < 0x80) {
                    char ascii;
                    if (keyboard_state.lshift_pressed || keyboard_state.rshift_pressed) {
                        ascii = keyboard_scancode_1_to_ascii_map_shifted[scancode];
                    } else {
                        ascii = keyboard_scancode_1_to_ascii_map[scancode];
                    }

                    if (ascii != 0) {
                        // Masukkan ke buffer jika karakter valid
                        uint16_t next_write_index = (keyboard_state.write_index + 1) % KEYBOARD_BUFFER_SIZE;
                        if (next_write_index != keyboard_state.read_index) {
                            keyboard_state.buffer[keyboard_state.write_index] = ascii;
                            keyboard_state.write_index = next_write_index;
                        }
                    }
                }
                break;
        }
    }
}

void keyboard_state_activate(void) {
    keyboard_state.keyboard_input_on = true;
}

void keyboard_state_deactivate(void) {
    keyboard_state.keyboard_input_on = false;
}

void get_keyboard_buffer(char *buf) {
    if (keyboard_state.read_index != keyboard_state.write_index) {
        *buf = keyboard_state.buffer[keyboard_state.read_index];
        keyboard_state.read_index = (keyboard_state.read_index + 1) % KEYBOARD_BUFFER_SIZE;
    } else {
        *buf = 0; // Buffer kosong
    }
}