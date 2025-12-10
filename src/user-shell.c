#include <stdint.h>
#include "header/filesystem/ext2.h"
#include "header/driver/disk.h"
#include "header/stdlib/string.h"

#define CMD_BUFFER_SIZE 256
#define MAX_ARGS 16
#define PROMPT_COLOR 0x0A // Hijau
#define DEFAULT_COLOR 0x0F // Putih
#define ERROR_COLOR 0x0C // Merah
#define DIR_COLOR 0x0B // Cyan
#define MAX_PATH_DIRS 8

struct ProcessCreateRequest {
    const char* executable_path;
    uint32_t argc;
    char** argv;
} __attribute__((packed));

struct ProcessInfo {
    uint32_t pid;
    char name[32];
    uint32_t state;
};

char cmd_buffer[CMD_BUFFER_SIZE];
char* argv[MAX_ARGS];
int argc;
uint32_t current_inode = 1; 
char path_dirs[MAX_PATH_DIRS][64]; 
int path_count = 0;

void puts(const char* str, uint8_t color);
int32_t syscall_exec(struct ProcessCreateRequest* req);
void exec_program(char* prog_name, int p_argc, char* p_argv[]);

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

int32_t syscall_exec(struct ProcessCreateRequest* req) {
    int32_t ret = -1;
    syscall(11, (uint32_t)req, (uint32_t)&ret, 0);
    return ret;
}

void syscall_kill(uint32_t pid) {
    bool ret;
    syscall(13, pid, (uint32_t)&ret, 0);
    if (ret) puts("Process killed.\n", DEFAULT_COLOR);
    else puts("Failed to kill process.\n", ERROR_COLOR);
}

void syscall_wait(uint32_t pid) {
    syscall(16, pid, 0, 0);
}

void syscall_ps(struct ProcessInfo* buffer, uint32_t max_count) {
    syscall(12, (uint32_t)buffer, max_count, 0);
}

void syscall_clear() {
    syscall(9, 0, 0, 0);
}

void init_path() {
    strcpy(path_dirs[0], "/");
    path_count = 1;
}

// Update fungsi exec untuk mencari di PATH
void exec_program(char* prog_name, int p_argc, char* p_argv[]) {
    struct ProcessCreateRequest req;
    req.argc = p_argc;
    req.argv = p_argv;

    int32_t ret = -1;
    
    // 1. Coba path langsung (misal user ketik "/clock")
    req.executable_path = prog_name;
    ret = syscall_exec(&req);
    
    if (ret > 0) {
        syscall_wait(ret);
        return; 
    }

    // 2. Jika tidak ada slash, cari di PATH (misal user ketik "clock")
    bool has_slash = false;
    for(size_t i=0; i<strlen(prog_name); i++) {
        if(prog_name[i] == '/') has_slash = true;
    }

    if (!has_slash) {
        char tmp_path[128];
        for (int i = 0; i < path_count; i++) {
            memset(tmp_path, 0, 128);
            strcpy(tmp_path, path_dirs[i]);
            
            if (path_dirs[i][strlen(path_dirs[i])-1] != '/') 
                strcat(tmp_path, "/");
            
            strcat(tmp_path, prog_name);
            
            req.executable_path = tmp_path;
            ret = syscall_exec(&req);
            
            if (ret > 0) {
                syscall_wait(ret);
                return;
            }
        }
    }
    
    puts("Command not found: ", ERROR_COLOR);
    puts(prog_name, ERROR_COLOR);
    puts("\n", ERROR_COLOR);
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

// Deklarasi fungsi command
void cmd_ls();
void cmd_cat(char* filename);
void cmd_cd(char* dirname);
void cmd_mkdir(char* dirname);
void cmd_rm(char* filename);
int cmd_cp(char* src, char* dst);
void cmd_mv(char* src, char* dst);
void cmd_find(char* filename);
void cmd_grep(char* pattern, char* filename);
void cmd_clear();
void cmd_ps();

int copy_recursive(uint32_t src_inode, uint32_t dst_parent_inode, char* dst_name);
void find_recursive(uint32_t current_inode, char* current_path, char* target_name);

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
    if (argc == 0) return;

    if (!strcmp(argv[0], "ls")) {
        cmd_ls();
    }
    else if (!strcmp(argv[0], "cat")) {
        if (argc >= 2) cmd_cat(argv[1]);
        else puts("Usage: cat <file>\n", ERROR_COLOR);
    }
    else if (!strcmp(argv[0], "cd")) {
        if (argc >= 2) cmd_cd(argv[1]);
        else puts("Usage: cd <directory>\n", ERROR_COLOR);
    }
    else if (!strcmp(argv[0], "mkdir")) {
        if (argc >= 2) cmd_mkdir(argv[1]);
        else puts("Usage: mkdir <directory>\n", ERROR_COLOR);
    }
    else if (!strcmp(argv[0], "rm")) {
        if (argc >= 2) cmd_rm(argv[1]);
        else puts("Usage: rm <file>\n", ERROR_COLOR);
    }
    else if (!strcmp(argv[0], "cp")) {
        if (argc >= 3) cmd_cp(argv[1], argv[2]);
        else puts("Usage: cp <src> <dst>\n", ERROR_COLOR);
    }
    else if (!strcmp(argv[0], "mv")) {
        if (argc >= 3) cmd_mv(argv[1], argv[2]);
        else puts("Usage: mv <src> <dst>\n", ERROR_COLOR);
    }
    else if (!strcmp(argv[0], "find")) {
        if (argc >= 2) cmd_find(argv[1]);
        else puts("Usage: find <name>\n", ERROR_COLOR);
    }
    else if (!strcmp(argv[0], "grep")) {
        if (argc >= 3) cmd_grep(argv[1], argv[2]);
        else puts("Usage: grep <pattern> <file>\n", ERROR_COLOR);
    }
    else if (!strcmp(argv[0], "clear")) {
        cmd_clear();
    }
    else if (!strcmp(argv[0], "ps")) {
        cmd_ps();
    }
    else if (!strcmp(argv[0], "clock")) {
        char* clock_argv[] = {"clock"};
        struct ProcessCreateRequest req = {
            .executable_path = "clock",
            .argc = 1,
            .argv = clock_argv
        };
        int32_t pid = syscall_exec(&req);
        if (pid > 0) puts("Clock started.\n", DEFAULT_COLOR);
        else puts("Failed to start clock.\n", ERROR_COLOR);
    }
    else if (!strcmp(argv[0], "kill")) {
        if (argc >= 2) {
            // Konversi string pid ke int (implementasi atoi sederhana)
            uint32_t pid = 0;
            char* s = argv[1];
            while(*s) { pid = pid*10 + (*s - '0'); s++; }
            syscall_kill(pid);
        }
    }
    else if (!strcmp(argv[0], "exec")) {
        if (argc >= 2) {
             exec_program(argv[1], argc - 1, &argv[1]);
        } else {
            puts("Usage: exec <program> [args...]\n", ERROR_COLOR);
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
    return 0;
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

int copy_recursive(uint32_t src_inode, uint32_t dst_parent_inode, char* dst_name) {
    struct EXT2DriverRequest req_check = {
        .buf = NULL, .name = ".", .name_len = 1,
        .parent_inode = src_inode, .buffer_size = 0
    };

    int8_t check_ret = read_directory(&req_check);
    if (check_ret == 1) return -1;
    
    struct EXT2DriverRequest req_mk = {
        .buf = NULL, .name = dst_name, .name_len = strlen(dst_name),
        .parent_inode = dst_parent_inode, .buffer_size = 0
    };
    if (write_file(&req_mk) != 0) return -1;

    uint32_t new_dst_inode = find_inode(&req_mk);
    if (new_dst_inode == 0) return -1;

    uint8_t dir_buf[BLOCK_SIZE * 4];
    struct EXT2DriverRequest req_ls = {
        .buf = dir_buf, .name = ".", .name_len = 1,
        .parent_inode = src_inode, .buffer_size = sizeof(dir_buf)
    };
    if (read_directory(&req_ls) != 0) return -1;

    struct EXT2DirectoryEntry* entry = (struct EXT2DirectoryEntry*)dir_buf;
    uint32_t offset = 0;
    while (offset < BLOCK_SIZE * 4) {
        if (entry->inode != 0) {
            char name[256];
            memset(name, 0, 256);
            memcpy(name, (void*)entry + sizeof(struct EXT2DirectoryEntry), entry->name_len);

            if (strcmp(name, ".") != 0 && strcmp(name, "..") != 0) {
                if (entry->file_type == EXT2_FT_DIR) {
                    copy_recursive(entry->inode, new_dst_inode, name);
                } else {
                    uint8_t file_buf[BLOCK_SIZE * 8];
                    struct EXT2DriverRequest r = {
                        .buf = file_buf, .name = name, .name_len = strlen(name),
                        .parent_inode = src_inode, .buffer_size = sizeof(file_buf)
                    };
                    
                    if (read_file(&r) == 0) {
                        struct EXT2DriverRequest w = {
                            .buf = file_buf, .name = name, .name_len = strlen(name),
                            .parent_inode = new_dst_inode, .buffer_size = strlen((char*)file_buf) 
                        };
                        write_file(&w);
                    }
                }
            }
        }
        offset += entry->rec_len;
        if (entry->rec_len == 0) break;
        entry = (struct EXT2DirectoryEntry*)(dir_buf + offset);
    }
    return 0;
}

uint32_t resolve_path(char* path) {
    char temp_path[256];
    strcpy(temp_path, path);
    
    uint32_t curr_inode = current_inode;
    
    if (path[0] == '/') {
        curr_inode = 1;
    }

    char* segment = strtok(temp_path, "/");
    while (segment != NULL) {
        struct EXT2DriverRequest req = {
            .name = segment, .name_len = strlen(segment), .parent_inode = curr_inode
        };
        uint32_t next_inode = find_inode(&req);

        if (next_inode == 0) {
            return 0;
        }

        curr_inode = next_inode;
        
        segment = strtok(NULL, "/");
    }
    
    return curr_inode;
}

void resolve_destination(char* src_path, char* dst_path, uint32_t* final_parent_inode, char* final_name) {
    char parent_path[256] = {0};
    int len = strlen(dst_path);
    int slash_idx = -1;
    
    for(int i = len - 1; i >= 0; i--) {
        if (dst_path[i] == '/') {
            slash_idx = i;
            break;
        }
    }

    if (slash_idx != -1) {
        if (slash_idx == 0) {
            strcpy(parent_path, "/");
        } else {
            memcpy(parent_path, dst_path, slash_idx);
            parent_path[slash_idx] = '\0';
        }
        
        *final_parent_inode = resolve_path(parent_path);
        strcpy(final_name, dst_path + slash_idx + 1);
    } else {
        *final_parent_inode = current_inode;
        strcpy(final_name, dst_path);
    }
    
    if (*final_parent_inode != 0) {
        struct EXT2DriverRequest req_check = {
            .name = final_name, .name_len = strlen(final_name), .parent_inode = *final_parent_inode
        };
        uint32_t possible_dir = find_inode(&req_check);
        
        if (possible_dir != 0) {
            struct EXT2DriverRequest req_is_dir = {
                .buf = NULL, .name = ".", .name_len = 1, .parent_inode = possible_dir, .buffer_size = 0
            };
            if (read_directory(&req_is_dir) != 1) { 
                *final_parent_inode = possible_dir;
                
                int src_len = strlen(src_path);
                int s_idx = -1;
                for(int k = src_len - 1; k >= 0; k--) {
                    if (src_path[k] == '/') { s_idx = k; break; }
                }
                strcpy(final_name, src_path + s_idx + 1);
            }
        }
    }
}

int cmd_cp(char* src, char* dst) {
    // --- 1. PARSING SOURCE (LOGIKA BARU) ---
    // Kita harus memecah src (misal "../intro.txt") menjadi Parent Inode dan Nama File
    
    char src_filename[256];
    uint32_t src_parent_inode;
    char src_path_copy[256];
    strcpy(src_path_copy, src);

    // Cari slash '/' terakhir untuk memisahkan folder dan file
    int slash_idx = -1;
    for(int i = strlen(src) - 1; i >= 0; i--) {
        if (src[i] == '/') {
            slash_idx = i;
            break;
        }
    }

    if (slash_idx != -1) {
        // Kasus ada path (misal: "../file" atau "/usr/file")
        if (slash_idx == 0) {
            // Kasus khusus: "/file" -> Parent adalah Root
            src_parent_inode = 1; 
        } else {
            src_path_copy[slash_idx] = '\0'; // Potong string untuk dapatkan path folder
            src_parent_inode = resolve_path(src_path_copy);
        }
        // Nama file adalah karakter setelah slash
        strcpy(src_filename, src + slash_idx + 1);
    } else {
        // Kasus file di direktori saat ini (tidak ada slash)
        src_parent_inode = current_inode;
        strcpy(src_filename, src);
    }

    // Validasi apakah folder parent source ditemukan
    if (src_parent_inode == 0) {
        puts("cp: source directory not found\n", ERROR_COLOR);
        return -1;
    }

    // Cari Inode file source yang sebenarnya
    struct EXT2DriverRequest req_src = {
        .name = src_filename, 
        .name_len = strlen(src_filename), 
        .parent_inode = src_parent_inode
    };
    uint32_t src_inode = find_inode(&req_src);

    if (src_inode == 0) {
        puts("cp: source file not found\n", ERROR_COLOR);
        return -1;
    }

    // --- 2. RESOLVE DESTINATION ---
    uint32_t dst_parent_inode;
    char dst_filename[256];
    resolve_destination(src, dst, &dst_parent_inode, dst_filename);
    
    if (dst_parent_inode == 0) {
        puts("cp: destination directory not found\n", ERROR_COLOR);
        return -1;
    }

    // --- 3. EKSEKUSI COPY ---
    // Cek Tipe Source (File atau Folder?)
    // PENTING: Gunakan src_parent_inode dan src_filename hasil parsing di atas
    uint8_t dummy[1];
    struct EXT2DriverRequest req_type = {
        .buf = dummy, 
        .name = src_filename, 
        .name_len = strlen(src_filename), 
        .parent_inode = src_parent_inode, 
        .buffer_size = 1
    };
    int8_t ret = read_directory(&req_type);

    if (ret == 1) { 
        // === KASUS FILE ===
        uint8_t buf[BLOCK_SIZE * 8]; // 4KB Buffer
        memset(buf, 0, sizeof(buf));
        
        req_type.buf = buf;
        req_type.buffer_size = sizeof(buf);
        
        // Baca dari src_parent_inode
        if (read_file(&req_type) == 0) {
            struct EXT2DriverRequest req_write = {
                .buf = buf, 
                .name = dst_filename,
                .name_len = strlen(dst_filename),
                .parent_inode = dst_parent_inode,
                .buffer_size = strlen((char*)buf)
            };
            
            if (write_file(&req_write) != 0) {
                puts("cp: error writing (file might exist)\n", ERROR_COLOR);
                return -1;
            }
        } else {
            puts("cp: error reading source\n", ERROR_COLOR);
            return -1;
        }
    } 
    else { 
        // === KASUS FOLDER ===
        if (copy_recursive(src_inode, dst_parent_inode, dst_filename) != 0)
            return -1;
    }
    
    return 0; // Sukses
}

void cmd_mv(char* src, char* dst) {
    // Coba copy dulu
    int res = cmd_cp(src, dst);
    
    if (res == 0) {
        // Jika copy sukses, hapus source
        cmd_rm(src);
    } else {
        // Jika copy gagal, jangan hapus source, dan pesan error sudah dicetak oleh cmd_cp
        puts("mv: failed to move\n", ERROR_COLOR);
    }
}

void find_recursive(uint32_t current_inode, char* current_path, char* target_name) {
    uint8_t dir_buf[BLOCK_SIZE * 4];
    struct EXT2DriverRequest req = {
        .buf = dir_buf, .name = ".", .name_len = 1,
        .parent_inode = current_inode, .buffer_size = sizeof(dir_buf)
    };

    if (read_directory(&req) != 0) return;

    struct EXT2DirectoryEntry* entry = (struct EXT2DirectoryEntry*)dir_buf;
    uint32_t offset = 0;

    while (offset < BLOCK_SIZE * 4) {
        if (entry->inode != 0) {
            char name[256];
            memset(name, 0, 256);
            memcpy(name, (void*)entry + sizeof(struct EXT2DirectoryEntry), entry->name_len);

            if (strcmp(name, ".") != 0 && strcmp(name, "..") != 0) {
                if (strcmp(name, target_name) == 0) {
                    puts(current_path, PROMPT_COLOR);
                    puts(name, PROMPT_COLOR);
                    puts("\n", DEFAULT_COLOR);
                }

                // Jika folder, recurse
                if (entry->file_type == EXT2_FT_DIR) {
                    char new_path[256];
                    memset(new_path, 0, 256);
                    strcpy(new_path, current_path);
                    strcat(new_path, name);
                    strcat(new_path, "/");
                    
                    find_recursive(entry->inode, new_path, target_name);
                }
            }
        }
        offset += entry->rec_len;
        if (entry->rec_len == 0) break;
        entry = (struct EXT2DirectoryEntry*)(dir_buf + offset);
    }
}

void cmd_find(char* filename) {
    puts("Searching for: ", DEFAULT_COLOR);
    puts(filename, DEFAULT_COLOR);
    puts("\n", DEFAULT_COLOR);
    
    find_recursive(current_inode, "./", filename);
}

void cmd_grep(char* pattern, char* filename) {
    uint8_t buf[BLOCK_SIZE * 16];
    memset(buf, 0, sizeof(buf));

    struct EXT2DriverRequest req = {
        .buf = buf, .name = filename, .name_len = strlen(filename),
        .parent_inode = current_inode, .buffer_size = sizeof(buf)
    };

    int8_t ret = read_file(&req);
    if (ret != 0) {
        puts("grep: file not found or invalid\n", ERROR_COLOR);
        return;
    }

    char* content = (char*)buf;
    char* line = strtok(content, "\n");
    
    int line_num = 1;
    while (line != NULL) {
        int line_len = strlen(line);
        int pat_len = strlen(pattern);
        bool found = false;

        for (int i = 0; i <= line_len - pat_len; i++) {
            bool match = true;
            for (int j = 0; j < pat_len; j++) {
                if (line[i+j] != pattern[j]) {
                    match = false;
                    break;
                }
            }
            if (match) {
                found = true;
                break;
            }
        }

        if (found) {
            puts(line, DEFAULT_COLOR);
            puts("\n", DEFAULT_COLOR);
        }

        line = strtok(NULL, "\n");
        line_num++;
    }
}

void cmd_clear() {
    syscall_clear();

    uint8_t buffer[BLOCK_SIZE * 8];
    memset(buffer, 0, sizeof(buffer));

    struct EXT2DriverRequest req = {
        .buf = buffer,
        .name = "wallpaper.txt",
        .name_len = 13,
        .parent_inode = 1, // Root inode
        .buffer_size = sizeof(buffer) - 1
    };

    int8_t ret = read_file(&req);

    if (ret == 0) {
        puts((char*)buffer, 0x0B); 
        puts("\n", DEFAULT_COLOR);
    } else {
        puts("Wallpaper not found.\n", ERROR_COLOR);
    }
}

/** @brief Implementasi 'ps' */
void cmd_ps() {
    struct ProcessInfo procs[16]; // Buffer untuk 16 proses
    memset(procs, 0, sizeof(procs));

    syscall_ps(procs, 16);

    puts("PID  | State      | Name\n", DEFAULT_COLOR);
    puts("----------------------------\n", DEFAULT_COLOR);

    for (int i = 0; i < 16; i++) {
        if (procs[i].pid == 0) break; // Terminator

        // Cetak PID (manual itoa sederhana karena tidak ada printf)
        char pid_str[16];
        int temp = procs[i].pid;
        int idx = 0;
        if (temp == 0) pid_str[idx++] = '0';
        while (temp > 0) {
            pid_str[idx++] = (temp % 10) + '0';
            temp /= 10;
        }
        // Reverse string PID
        for(int j=0; j<idx/2; j++) {
            char t = pid_str[j];
            pid_str[j] = pid_str[idx-1-j];
            pid_str[idx-1-j] = t;
        }
        pid_str[idx] = '\0';
        
        puts(pid_str, DEFAULT_COLOR);
        
        // Spasi alignment sederhana
        if (procs[i].pid < 10) puts("    | ", DEFAULT_COLOR);
        else puts("   | ", DEFAULT_COLOR);

        // Cetak State
        switch(procs[i].state) {
            case 0: puts("READY      | ", DEFAULT_COLOR); break;
            case 1: puts("RUNNING    | ", 0x0A); break; // Hijau
            case 2: puts("BLOCKED    | ", ERROR_COLOR); break;
            default: puts("UNKNOWN    | ", ERROR_COLOR); break;
        }

        // Cetak Nama
        puts(procs[i].name, DEFAULT_COLOR);
        puts("\n", DEFAULT_COLOR);
    }
}