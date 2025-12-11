#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "header/filesystem/ext2.h"
#include "header/driver/disk.h"
#include "header/stdlib/string.h"

// Ubah ukuran disk menjadi 16 MB
#define DISK_SIZE (16 * 1024 * 1024)

uint8_t *image_storage;
uint8_t *file_buffer;

void read_blocks(void *ptr, uint32_t logical_block_address, uint8_t block_count) {
    for (int i = 0; i < block_count; i++) {
        memcpy(
            (uint8_t*) ptr + BLOCK_SIZE*i, 
            image_storage + BLOCK_SIZE*(logical_block_address+i), 
            BLOCK_SIZE
        );
    }
}

void write_blocks(const void *ptr, uint32_t logical_block_address, uint8_t block_count) {
    for (int i = 0; i < block_count; i++) {
        memcpy(
            image_storage + BLOCK_SIZE*(logical_block_address+i), 
            (uint8_t*) ptr + BLOCK_SIZE*i, 
            BLOCK_SIZE
        );
    }
}

const char* basename(const char* path) {
    const char* s = strrchr(path, '/');
    if (s == NULL) return path;
    return s + 1;
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        fprintf(stderr, "Usage: ./inserter <file> <parent_inode> <image>\n");
        exit(1);
    }

    char *file_path = argv[1];
    uint32_t parent_inode = atoi(argv[2]);
    char *image_path = argv[3];

    // 1. Alokasi Memori 16MB untuk Disk Image
    image_storage = malloc(DISK_SIZE);
    if (image_storage == NULL) {
        fprintf(stderr, "Failed to allocate memory for disk image\n");
        exit(1);
    }

    // 2. Alokasi Buffer File (Max 16MB)
    file_buffer = malloc(DISK_SIZE);
    if (file_buffer == NULL) {
        fprintf(stderr, "Failed to allocate memory for file buffer\n");
        free(image_storage);
        exit(1);
    }

    // 3. Baca Disk Image
    FILE *f_image = fopen(image_path, "r+b");
    if (f_image == NULL) {
        fprintf(stderr, "Failed to open disk image: %s\n", image_path);
        free(image_storage);
        free(file_buffer);
        exit(1);
    }
    // Baca seluruh ukuran disk
    size_t read_size = fread(image_storage, 1, DISK_SIZE, f_image);
    if (read_size < DISK_SIZE) {
        // Jika file asli < 16MB, sisa memori sudah 0 karena malloc? 
        // Sebaiknya memset 0 sisa jika perlu, tapi fread cukup.
        printf("Warning: Disk image loaded is smaller than memory buffer (%ld bytes)\n", read_size);
    }

    // 4. Baca File Target
    FILE *f_target = fopen(file_path, "rb");
    if (f_target == NULL) {
        fprintf(stderr, "Failed to open file: %s\n", file_path);
        fclose(f_image);
        exit(1);
    }
    fseek(f_target, 0, SEEK_END);
    size_t filesize = ftell(f_target);
    fseek(f_target, 0, SEEK_SET);
    fread(file_buffer, filesize, 1, f_target);
    fclose(f_target);

    const char* file_name = basename(file_path);
    printf("Inserting: %s (%ld bytes) -> Inode %u\n", file_name, filesize, parent_inode);

    // 5. Initialize & Write
    initialize_filesystem_ext2();

    struct EXT2DriverRequest request = {
        .buf = file_buffer,
        .buffer_size = filesize,
        .name = (char*)file_name,
        .name_len = strlen(file_name),
        .parent_inode = parent_inode
    };
    
    int8_t ret = write(&request);
    if (ret != 0) printf("Write failed with code: %d\n", ret);
    else printf("Write success\n");

    // 6. Simpan Kembali ke Disk
    fseek(f_image, 0, SEEK_SET);
    fwrite(image_storage, 1, DISK_SIZE, f_image);
    fclose(f_image);

    free(image_storage);
    free(file_buffer);
    return 0;
}