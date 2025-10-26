#include <stdint.h>
#include <stdbool.h>
#include "header/cpu/gdt.h"
#include "header/kernel-entrypoint.h"
#include "header/cpu/idt.h"
#include "header/driver/framebuffer.h"
#include "header/cpu/interrupt.h"
#include "header/driver/keyboard.h"
#include "header/driver/disk.h"
#include "header/filesystem/ext2.h"
#include "header/stdlib/string.h"

extern void load_gdt(struct GDTR* gdtr);
extern struct EXT2Superblock superblock;

// Helper mencari karakter terakhir pada suatu baris
uint8_t find_last_col_in_row(uint8_t row) {
    uint8_t *framebuffer = (uint8_t*) FRAMEBUFFER_MEMORY_OFFSET;
    
    for (int col = FRAMEBUFFER_WIDTH - 1; col >= 0; col--) {
        uint16_t index = (row * 80 + col) * 2;
        char c = framebuffer[index];
        
        if (c != ' ') {
            return col + 1;
        }
    }
    
    return 0;
}

void write_status(uint8_t row, const char *msg, bool success) {
    uint8_t fg = success ? 0xA : 0xC;
    for (int i = 0; msg[i] != '\0'; i++) {
        framebuffer_write(row, i, msg[i], fg, 0x0);
    }
}

void hex_to_string(uint16_t value, char* output) {
    const char* hex_chars = "0123456789ABCDEF";
    output[0] = '0';
    output[1] = 'x';
    for(int i = 0; i < 4; i++) {
        output[5 - i] = hex_chars[value & 0xF];
        value >>= 4;
    }
    output[6] = '\0';
}

void kernel_setup(void) {
    // --- SETUP DASAR ---
    load_gdt(&_gdt_gdtr);
    pic_remap();
    initialize_idt();
    
    framebuffer_clear();
    framebuffer_set_cursor(0, 0);
    
    uint8_t row_test = 0;
    int8_t err_code;

    // 1. Test Disk Driver
    uint8_t write_buffer[512];
    uint8_t read_buffer[512];
    for (int i = 0; i < 512; i++) { write_buffer[i] = i % 16; }
    write_blocks(write_buffer, 100, 1);
    read_blocks(read_buffer, 100, 1);
    bool disk_test_passed = memcmp(write_buffer, read_buffer, 512) == 0;
    write_status(row_test++, "1. DISK DRIVER R/W TEST", disk_test_passed);

    // 2. Test FS Initializer (akan load sample-image.bin)
    initialize_filesystem_ext2(); 
    
    bool init_test_passed = (superblock.s_magic == EXT2_SUPER_MAGIC);
    
    char magic_msg[50];
    if (init_test_passed) {
        strcpy(magic_msg, "2. FS INIT: MAGIC OK");
    } else {
        strcpy(magic_msg, "2. FS INIT: BAD MAGIC=");
        char temp[20];
        hex_to_string(superblock.s_magic, temp);
        strcat(magic_msg, temp);
    }
    write_status(row_test++, magic_msg, init_test_passed);
    
    // Stop jika init gagal
    if (!init_test_passed) {
        write_status(row_test++, "FS INIT FAILED - STOPPING", false);
        while(1);
    }
    
    // --- 3. Uji CRUD: Read Directory (Root '/') ---
    uint8_t dir_buffer[2 * BLOCK_SIZE];
    struct EXT2DriverRequest root_dir_request = {
        .buf = dir_buffer,
        .name = (char*) "/",
        .name_len = 1,
        .parent_inode = 1,
        .buffer_size = 2 * BLOCK_SIZE,
    };
    err_code = read_directory(&root_dir_request);
    
    bool dir_read_passed = (err_code == 0);
    write_status(row_test++, "3. READ DIR (Root /) TEST", dir_read_passed);

    // --- 4. Test: Cari folder1 yang SUDAH ADA di sample-image.bin ---
    uint32_t folder1_inode = find_entry_in_dir(1, "folder1", 7);
    
    char debug_msg[50];
    strcpy(debug_msg, "4. FIND folder1 inode=");
    char temp[10];
    hex_to_string(folder1_inode, temp);
    strcat(debug_msg, temp);
    write_status(row_test++, debug_msg, folder1_inode != 0);

    // --- 5. Test: Baca file tpazolite yang SUDAH ADA ---
    bool file_read_passed = false;
    if (folder1_inode != 0) {
        uint8_t file_buffer[BLOCK_SIZE]; 
        struct EXT2DriverRequest file_request = {
            .buf = file_buffer,
            .name = (char*) "tpazolite",
            .name_len = 9,
            .parent_inode = folder1_inode, 
            .buffer_size = BLOCK_SIZE,
        };
        err_code = read(file_request);
        file_read_passed = (err_code == 0);
    }
    write_status(row_test++, "5. READ FILE (tpazolite) TEST", file_read_passed);

    // --- 6. Test: Baca directory folder1 ---
    bool read_dir_folder1_passed = false;
    if (folder1_inode != 0) {
        uint8_t folder_buffer[2 * BLOCK_SIZE];
        struct EXT2DriverRequest folder_request = {
            .buf = folder_buffer,
            .name = (char*) "folder1",
            .name_len = 7,
            .parent_inode = 1,
            .buffer_size = 2 * BLOCK_SIZE,
        };
        err_code = read_directory(&folder_request);
        read_dir_folder1_passed = (err_code == 0);
    }
    write_status(row_test++, "6. READ DIR (folder1) TEST", read_dir_folder1_passed);

    // --- 7. Test WRITE: Buat folder baru (test_folder) ---
    struct EXT2DriverRequest write_folder_req = {
        .buf = NULL,
        .name = (char*) "test_folder",
        .name_len = 11,
        .parent_inode = 1,
        .buffer_size = 0,  // 0 = directory
    };
    err_code = write(&write_folder_req);
    bool write_folder_passed = (err_code == 0);
    write_status(row_test++, "7. WRITE NEW FOLDER TEST", write_folder_passed);

    // --- 8. Verify folder baru dibuat ---
    uint32_t test_folder_inode = find_entry_in_dir(1, "test_folder", 11);
    char verify_msg[50];
    strcpy(verify_msg, "8. VERIFY test_folder inode=");
    hex_to_string(test_folder_inode, temp);
    strcat(verify_msg, temp);
    write_status(row_test++, verify_msg, test_folder_inode != 0);
    
    // --- 9. Aktivasi Keyboard ---
    write_status(row_test++, "9. KEYBOARD READY. START TYPING...", true);
    activate_keyboard_interrupt();
    uint8_t row = row_test;
    uint8_t col = 0;
    keyboard_state_activate();
    
    while (true) {
        char ch;
        get_keyboard_buffer(&ch);
        
        if (ch != 0) {
            if (ch == '\n') {
                row++;
                col = 0;
                if (row >= FRAMEBUFFER_HEIGHT) row = FRAMEBUFFER_HEIGHT - 1;
            } else if (ch == '\b') {
                if (col > 0) {
                    col--;
                } else if (row > 0) {
                    row--;
                    col = find_last_col_in_row(row);
                }
                framebuffer_write(row, col, ' ', 0x7, 0x0);
            } else {
                framebuffer_write(row, col, ch, 0x7, 0x0);
                col++;
                if (col >= FRAMEBUFFER_WIDTH) {
                    col = 0;
                    row++;
                    if (row >= FRAMEBUFFER_HEIGHT) row = FRAMEBUFFER_HEIGHT - 1;
                }
            }
            framebuffer_set_cursor(row, col);
        }
    }
}