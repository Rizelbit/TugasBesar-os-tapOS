#include <stdint.h>
#include "header/filesystem/ext2.h"
#include "header/driver/disk.h"

#define CMD_BUFFER_SIZE 256
#define MAX_ARGS 16
#define PROMPT_COLOR 0x0A // Hijau
#define DEFAULT_COLOR 0x0F // Putih
#define ERROR_COLOR 0x0C // Merah
#define DIR_COLOR 0x0B // Cyan

/**
 * @brief Wrapper C untuk memanggil interrupt syscall 0x30
 */
void syscall(uint32_t eax, uint32_t ebx, uint32_t ecx, uint32_t edx) {
    // Pindahkan nilai register C ke register CPU
    __asm__ volatile("mov %0, %%ebx" : /* <Empty> */ : "r"(ebx));
    __asm__ volatile("mov %0, %%ecx" : /* <Empty> */ : "r"(ecx));
    __asm__ volatile("mov %0, %%edx" : /* <Empty> */ : "r"(edx));
    __asm__ volatile("mov %0, %%eax" : /* <Empty> */ : "r"(eax));
    
    // Panggil interrupt
    __asm__ volatile("int $0x30");
}

/** @brief Syscall 6: Mencetak string ke layar */
void puts(const char* str, uint8_t color) {
    syscall(6, (uint32_t)str, strlen(str), (uint32_t)color);
}

/** @brief Syscall 4: Mengambil satu karakter dari buffer keyboard */
char getchar() {
    char c = 0;
    syscall(4, (uint32_t)&c, 0, 0);
    return c;
}

/** @brief Syscall 7: Mengaktifkan input keyboard */
void activate_keyboard() {
    syscall(7, 0, 0, 0);
}

/** @brief Syscall 0: Membaca file */
int8_t read_file(struct EXT2DriverRequest* req) {
    int8_t retcode = -1;
    syscall(0, (uint32_t)req, (uint32_t)&retcode, 0);
    return retcode;
}

/** @brief Syscall 1: Membaca direktori */
int8_t read_directory(struct EXT2DriverRequest* req) {
    int8_t retcode = -1;
    syscall(1, (uint32_t)req, (uint32_t)&retcode, 0);
    return retcode;
}

/** @brief Syscall 2: Menulis file atau direktori */
int8_t write_file(struct EXT2DriverRequest* req) {
    int8_t retcode = -1;
    syscall(2, (uint32_t)req, (uint32_t)&retcode, 0);
    return retcode;
}

/** @brief Syscall 3: Menghapus file atau direktori */
int8_t delete_file(struct EXT2DriverRequest* req) {
    int8_t retcode = -1;
    syscall(3, (uint32_t)req, (uint32_t)&retcode, 0);
    return retcode;
}

/** @brief Syscall 8: Menemukan inode sebuah entry */
uint32_t find_inode(struct EXT2DriverRequest* req) {
    uint32_t inode_num = 0;
    syscall(8, (uint32_t)req, (uint32_t)&inode_num, 0);
    return inode_num;
}

// State Shell
char cmd_buffer[CMD_BUFFER_SIZE];
char* argv[MAX_ARGS];
int argc;
// Inode direktori saat ini. Dimulai dari 1 (root).
uint32_t current_inode = 1; 

// Deklarasi fungsi command
void cmd_ls();
void cmd_cat(char* filename);
void cmd_cd(char* dirname);
void cmd_mkdir(char* dirname);
void cmd_rm(char* filename);

/** @brief Membaca satu baris perintah dari user */
void read_command() {
    int i = 0;
    char c;
    memset(cmd_buffer, 0, CMD_BUFFER_SIZE); // Bersihkan buffer

    while (i < CMD_BUFFER_SIZE - 1) {
        c = getchar();
        if (c == 0) continue; // Buffer keyboard kosong

        if (c == '\n') { // Enter
            cmd_buffer[i] = '\0';
            syscall(5, (uint32_t)'\n', DEFAULT_COLOR, 0); // Echo newline
            return;
        } else if (c == '\b') { // Backspace
            if (i > 0) {
                i--;
                cmd_buffer[i] = '\0';
                syscall(5, (uint32_t)'\b', DEFAULT_COLOR, 0); // Echo backspace
            }
        } else {
            cmd_buffer[i] = c;
            syscall(5, (uint32_t)c, DEFAULT_COLOR, 0); // Echo karakter
            i++;
        }
    }
    // Jika buffer penuh, selesaikan saja
    cmd_buffer[i] = '\0';
    syscall(5, (uint32_t)'\n', DEFAULT_COLOR, 0);
}

/** @brief Mem-parsing buffer perintah menjadi argc dan argv */
void parse_command() {
    argc = 0;
    char* token = strtok(cmd_buffer, " "); // Pisahkan dengan spasi
    while (token != NULL && argc < MAX_ARGS) {
        argv[argc] = token;
        argc++;
        token = strtok(NULL, " ");
    }
}

/** @brief Mengevaluasi dan menjalankan perintah */
void eval_command() {
    if (argc == 0) {
        return; // Tidak ada input
    }

    if (strcmp(argv[0], "ls") == 0) {
        cmd_ls();
    } else if (strcmp(argv[0], "cat") == 0) {
        if (argc > 1) {
            cmd_cat(argv[1]);
        } else {
            puts("cat: missing operand\n", ERROR_COLOR);
        }
    } else if (strcmp(argv[0], "cd") == 0) {
        if (argc > 1) {
            cmd_cd(argv[1]);
        } else {
            puts("cd: missing operand\n", ERROR_COLOR);
        }
    } else if (strcmp(argv[0], "mkdir") == 0) {
        if (argc > 1) {
            cmd_mkdir(argv[1]);
        } else {
            puts("mkdir: missing operand\n", ERROR_COLOR);
        }
    } else if (strcmp(argv[0], "rm") == 0) {
        if (argc > 1) {
            cmd_rm(argv[1]);
        } else {
            puts("rm: missing operand\n", ERROR_COLOR);
        }
    }
    else {
        puts("Unknown command: ", ERROR_COLOR);
        puts(argv[0], ERROR_COLOR);
        puts("\n", ERROR_COLOR);
    }
}

/** @brief Entry point program shell */
int main(void) {
    activate_keyboard();
    puts("Selamat datang di tapOS!\n", 0x0E);

    while (true) {
        puts("user@tapOS:~$ ", PROMPT_COLOR);
        read_command();
        parse_command();
        eval_command();
    }
    return 0; // Tidak akan pernah tercapai
}

// --- Implementasi Perintah ---

/** @brief Implementasi 'ls' */
void cmd_ls() {
    // Buffer untuk menampung entri direktori
    // Alokasikan di stack. 4 blok = 2048 bytes.
    uint8_t dir_buffer[BLOCK_SIZE * 4]; 
    
    struct EXT2DriverRequest ls_req = {
        .buf = dir_buffer,
        .name = ".", 
        .name_len = 1,
        .parent_inode = current_inode,
        .buffer_size = BLOCK_SIZE * 4
    };

    // Gunakan syscall 1 (read_directory)
    int8_t ret = read_directory(&ls_req);
    
    if (ret != 0) {
        puts("ls: cannot read directory\n", ERROR_COLOR);
        return;
    }

    // Loop melalui buffer sebagai EXT2DirectoryEntry
    uint32_t offset = 0;
    
    struct EXT2DirectoryEntry* entry = (struct EXT2DirectoryEntry*) dir_buffer;
    
    while (offset < BLOCK_SIZE) {
        if (entry->inode == 0) { // Entri tidak terpakai
            offset += entry->rec_len;
            entry = (struct EXT2DirectoryEntry*)(dir_buffer + offset);
            continue;
        }

        // Ambil nama file
        char filename[256];
        memset(filename, 0, 256);
        memcpy(filename, (void*)entry + sizeof(struct EXT2DirectoryEntry), entry->name_len);
        
        puts(filename, DEFAULT_COLOR);
        
        if (entry->file_type == EXT2_FT_DIR) {
            puts("/", DIR_COLOR); 
        }
        puts("  ", DEFAULT_COLOR); // Spasi

        offset += entry->rec_len;
        if (entry->rec_len == 0) break; // Antisipasi rec_len rusak
        entry = (struct EXT2DirectoryEntry*)(dir_buffer + offset);
    }
    puts("\n", DEFAULT_COLOR);
}

/** @brief Implementasi 'cat' */
void cmd_cat(char* filename) {
    // Buffer untuk isi file
    uint8_t file_buffer[BLOCK_SIZE * 8]; // Max 4KB
    memset(file_buffer, 0, BLOCK_SIZE * 8); // Pastikan buffer bersih
    
    struct EXT2DriverRequest req = {
        .buf = file_buffer,
        .name = filename,
        .name_len = strlen(filename),
        .parent_inode = current_inode,
        .buffer_size = BLOCK_SIZE * 8 - 1 // Sisakan 1 byte untuk null terminator
    };
    
    int8_t ret = read_file(&req); // Syscall 0
    
    if (ret == 1) {
        puts("cat: '", ERROR_COLOR);
        puts(filename, ERROR_COLOR);
        puts("' is a directory\n", ERROR_COLOR);
    } else if (ret == 3) {
        puts("cat: file not found\n", ERROR_COLOR);
    } else if (ret != 0) {
        puts("cat: error reading file\n", ERROR_COLOR);
    } else {
        puts((char*)file_buffer, DEFAULT_COLOR);
        puts("\n", DEFAULT_COLOR);
    }
}

/** @brief Implementasi 'cd' */
void cmd_cd(char* dirname) {
    struct EXT2DriverRequest req = {0};
    req.parent_inode = current_inode;
    req.name = dirname;
    req.name_len = strlen(dirname);

    // 1. Panggil syscall 8 untuk menemukan inode
    uint32_t new_inode = find_inode(&req);

    if (new_inode == 0) {
        puts("cd: directory not found\n", ERROR_COLOR);
        return;
    }

    uint8_t dummy_buf[1];
    req.buf = dummy_buf;
    req.buffer_size = 1;

    int8_t ret = read_directory(&req);

    if (ret == 1) {
        puts("cd: not a directory\n", ERROR_COLOR);
    } else if (ret == 0 || ret == 2) {
        current_inode = new_inode;
    } else {
        puts("cd: read error\n", ERROR_COLOR);
    }
}

/** @brief Implementasi 'mkdir' */
void cmd_mkdir(char* dirname) {
    struct EXT2DriverRequest req = {0};
    req.parent_inode = current_inode;
    req.name = dirname;
    req.name_len = strlen(dirname);
    req.buffer_size = 0; 

    // Panggil syscall 2 (write)
    int8_t ret = write_file(&req);

    if (ret == 1) { // Error code 1 = "Entry sudah ada"
        puts("mkdir: directory already exists\n", ERROR_COLOR);
    } else if (ret != 0) {
        puts("mkdir: an error occurred\n", ERROR_COLOR);
    }
}

/** @brief Implementasi 'rm' */
void cmd_rm(char* filename) {
    struct EXT2DriverRequest req = {0};
    req.parent_inode = current_inode;
    req.name = filename;
    req.name_len = strlen(filename);

    // Panggil syscall 3 (delete)
    int8_t ret = delete_file(&req);

    if (ret == 1) {
        puts("rm: file or directory not found\n", ERROR_COLOR);
    } else if (ret == 2) {
        puts("rm: directory is not empty\n", ERROR_COLOR);
    } else if (ret != 0) {
        puts("rm: an error occurred\n", ERROR_COLOR);
    }
}