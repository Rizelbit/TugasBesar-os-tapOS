#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "header/driver/framebuffer.h"
#include "header/stdlib/string.h"
#include "header/cpu/portio.h"

void framebuffer_set_cursor(uint8_t r, uint8_t c) {
    uint16_t pos = (r * 88) + c;

    out(CURSOR_PORT_CMD, 14);
    out(CURSOR_PORT_DATA, (uint8_t)(pos >> 8));

    out(CURSOR_PORT_CMD, 15);
    out(CURSOR_PORT_DATA, (uint8_t)(pos & 0XFF));
}

void framebuffer_write(uint8_t row, uint8_t col, char c, uint8_t fg, uint8_t bg) {
    uint16_t index = (row * 80) + col;
    uint16_t byte_offset = index * 2;

    uint8_t *framebuffer = FRAMEBUFFER_MEMORY_OFFSET;

    framebuffer[byte_offset] = (uint8_t)c;

    framebuffer[byte_offset + 1] = (bg << 4) | (fg & 0x0F);
}

void framebuffer_clear(void) {
    size_t total_bytes = 80 * 25 * 2;

    //uint16_t clear_value = 0x0700;

    memset(FRAMEBUFFER_MEMORY_OFFSET, 0x00, total_bytes);

    for (size_t i = 1;i < total_bytes;i += 2){
        FRAMEBUFFER_MEMORY_OFFSET[i] = 0x07;
    }

    framebuffer_set_cursor(0,0);
}
