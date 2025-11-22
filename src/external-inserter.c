#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

// Header dari OS Anda
#include "header/filesystem/ext2.h"
#include "header/driver/disk.h"
#include "header/stdlib/string.h"

// Global variable untuk simulasi disk
uint8_t *image_storage = NULL;
uint8_t *file_buffer = NULL;

// Implementasi read/write_blocks untuk host
void read_blocks(void *ptr, uint32_t logical_block_address, uint8_t block_count) {
    if (!image_storage || !ptr) return;
    
    for (int i = 0; i < block_count; i++) {
        memcpy(
            (uint8_t*) ptr + BLOCK_SIZE*i, 
            image_storage + BLOCK_SIZE*(logical_block_address+i), 
            BLOCK_SIZE
        );
    }
}

void write_blocks(const void *ptr, uint32_t logical_block_address, uint8_t block_count) {
    if (!image_storage || !ptr) return;
    
    for (int i = 0; i < block_count; i++) {
        memcpy(
            image_storage + BLOCK_SIZE*(logical_block_address+i), 
            (uint8_t*) ptr + BLOCK_SIZE*i, 
            BLOCK_SIZE
        );
    }
}

// Fungsi helper untuk mendapatkan nama file dari path
const char* get_basename(const char* path) {
    if (!path) return NULL;
    
    const char* s = strrchr(path, '/');
    if (s == NULL) {
        return path;
    } else {
        return s + 1;
    }
}

// Tambahkan implementasi strrchr jika belum ada
char* strrchr(const char *s, int c) {
    const char *last = NULL;
    
    if (!s) return NULL;
    
    do {
        if (*s == (char)c) {
            last = s;
        }
    } while (*s++);
    
    return (char*)last;
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        fprintf(stderr, "Usage: %s <file_to_insert> <parent_inode> <disk_image>\n", argv[0]);
        fprintf(stderr, "Example: %s bin/shell 1 bin/storage.bin\n", argv[0]);
        return 1;
    }

    char *file_path = argv[1];
    uint32_t parent_inode = (uint32_t)atoi(argv[2]);
    char *image_path = argv[3];

    // Validasi parent_inode
    if (parent_inode == 0 && strcmp(argv[2], "0") != 0) {
        fprintf(stderr, "Error: Invalid parent inode\n");
        return 1;
    }

    // Alokasi memori untuk disk image (4MB)
    image_storage = (uint8_t*)calloc(4 * 1024 * 1024, 1);
    if (!image_storage) {
        fprintf(stderr, "Error: Failed to allocate memory for disk image\n");
        return 1;
    }

    // Alokasi memori untuk file buffer (4MB max)
    file_buffer = (uint8_t*)calloc(4 * 1024 * 1024, 1);
    if (!file_buffer) {
        fprintf(stderr, "Error: Failed to allocate memory for file buffer\n");
        free(image_storage);
        return 1;
    }

    // Baca disk image
    FILE *f_image = fopen(image_path, "r+b");
    if (!f_image) {
        fprintf(stderr, "Error: Failed to open disk image: %s\n", image_path);
        free(image_storage);
        free(file_buffer);
        return 1;
    }
    
    size_t read_size = fread(image_storage, 1, 4 * 1024 * 1024, f_image);
    if (read_size == 0) {
        fprintf(stderr, "Error: Failed to read disk image\n");
        fclose(f_image);
        free(image_storage);
        free(file_buffer);
        return 1;
    }

    // Baca file yang akan dimasukkan
    FILE *f_target = fopen(file_path, "rb");
    if (!f_target) {
        fprintf(stderr, "Error: Failed to open target file: %s\n", file_path);
        fclose(f_image);
        free(image_storage);
        free(file_buffer);
        return 1;
    }
    
    // Dapatkan ukuran file
    fseek(f_target, 0, SEEK_END);
    long filesize_long = ftell(f_target);
    fseek(f_target, 0, SEEK_SET);
    
    if (filesize_long < 0) {
        fprintf(stderr, "Error: Failed to get file size\n");
        fclose(f_target);
        fclose(f_image);
        free(image_storage);
        free(file_buffer);
        return 1;
    }
    
    size_t filesize = (size_t)filesize_long;
    
    // Validasi ukuran file
    if (filesize > 1024 * 1024) {  // Max 1MB untuk safety
        fprintf(stderr, "Error: File too large (max 1MB, got %zu bytes)\n", filesize);
        fclose(f_target);
        fclose(f_image);
        free(image_storage);
        free(file_buffer);
        return 1;
    }
    
    // Baca file content
    size_t bytes_read = fread(file_buffer, 1, filesize, f_target);
    fclose(f_target);
    
    if (bytes_read != filesize) {
        fprintf(stderr, "Warning: Read %zu bytes, expected %zu bytes\n", bytes_read, filesize);
        filesize = bytes_read;
    }

    // Dapatkan nama file saja (basename)
    const char* file_name = get_basename(file_path);
    if (!file_name || strlen(file_name) == 0) {
        fprintf(stderr, "Error: Invalid filename\n");
        fclose(f_image);
        free(image_storage);
        free(file_buffer);
        return 1;
    }
    
    uint8_t file_name_len = (uint8_t)strlen(file_name);
    
    // Validasi panjang nama file (max 255)
    if (file_name_len > 255) {
        fprintf(stderr, "Error: Filename too long (max 255 chars)\n");
        fclose(f_image);
        free(image_storage);
        free(file_buffer);
        return 1;
    }

    printf("File Path: '%s'\n", file_path);
    printf("File Name: '%s' (%u bytes), Size: %zu bytes\n", file_name, file_name_len, filesize);
    printf("Parent Inode: %u, Disk: '%s'\n", parent_inode, image_path);

    // Inisialisasi filesystem
    initialize_filesystem_ext2();

    // Buat request
    struct EXT2DriverRequest request;
    memset(&request, 0, sizeof(struct EXT2DriverRequest));
    
    request.buf = file_buffer;
    request.buffer_size = (uint32_t)filesize;
    request.name = (char*)file_name;
    request.name_len = file_name_len;
    request.parent_inode = parent_inode;
    
    // Tulis file ke filesystem
    int8_t retcode = write(&request);
    
    // Output hasil
    if (retcode == 0) {
        printf("✓ Write success\n");
    } else if (retcode == 1) {
        printf("✗ Error: File/folder already exists\n");
    } else if (retcode == 2) {
        printf("✗ Error: Invalid parent inode\n");
    } else {
        printf("✗ Error: Unknown error (code: %d)\n", retcode);
    }

    // Tulis kembali disk image
    rewind(f_image);
    size_t written = fwrite(image_storage, 1, 4 * 1024 * 1024, f_image);
    fclose(f_image);
    
    if (written != 4 * 1024 * 1024) {
        fprintf(stderr, "Warning: Wrote %zu bytes, expected %d bytes\n", written, 4 * 1024 * 1024);
    }

    // Cleanup
    free(image_storage);
    free(file_buffer);

    return (retcode == 0) ? 0 : 1;
}