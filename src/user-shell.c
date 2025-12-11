#include <stdint.h>
#include "header/filesystem/ext2.h"
#include "header/driver/disk.h"
#include "header/stdlib/string.h"

#define CMD_BUFFER_SIZE 256
#define MAX_ARGS 16
#define PROMPT_STR "user@tapOS"
#define PROMPT_COLOR 0x0A // Hijau Terang
#define PATH_COLOR   0x09 // Biru Terang
#define SEPARATOR_COLOR 0x0F // Putih
#define ERROR_COLOR 0x0C // Merah
#define OUTPUT_COLOR 0x07 // Abu-abu terang (Standard)
#define DIR_COLOR 0x0B // Cyan
#define HEADER_COLOR 0x0E // Kuning
#define MAX_PATH_DIRS 8
#define PATH_CONFIG_FILE "path.cfg"

#define NOTE_C4  262  // Ref C3
#define NOTE_CS4 278  // Ref C3sus
#define NOTE_D4  294  // Ref D3
#define NOTE_DS4 312  // Ref D3sus
#define NOTE_E4  330  // Ref E3
#define NOTE_F4  350  // Ref F3
#define NOTE_FS4 370  // Ref F3sus
#define NOTE_G4  392  // Ref G3
#define NOTE_GS4 416  // Ref G3sus
#define NOTE_A4  440  // Ref A3
#define NOTE_AS4 466  // Ref A3sus
#define NOTE_B4  494  // Ref B3
#define NOTE_C5  524  // Ref C4
#define NOTE_CS5 554  // Ref C4sus
#define NOTE_D5  588  // Ref D4
#define NOTE_DS5 622  // Ref D4sus
#define NOTE_E5  660  // Ref E4
#define NOTE_F5  698  // Ref F4
#define NOTE_FS5 740  // Ref F4sus
#define NOTE_G5  784  // Ref G4
#define NOTE_GS5 830  // Ref G4sus
#define NOTE_A5  880  // Ref A4
#define NOTE_AS5 932  // Ref A4sus
#define NOTE_B5  988  // Ref B4
#define NOTE_C6  1046 // Ref C5

uint8_t fs_buffer[BLOCK_SIZE * 16];
uint8_t dir_list_buf[BLOCK_SIZE * 4];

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
char current_path_str[256] = "/";
char path_dirs[MAX_PATH_DIRS][64]; 
int path_count = 0;

void puts(const char* str, uint8_t color);
int32_t syscall_exec(struct ProcessCreateRequest* req);
void exec_program(char* prog_name, int p_argc, char* p_argv[]);

void load_persistent_path();
void save_persistent_path();
void cmd_export();

/**
 * @brief Wrapper C untuk memanggil interrupt syscall 0x30
 */
void syscall(uint32_t eax, uint32_t ebx, uint32_t ecx, uint32_t edx) {
    __asm__ volatile("mov %0, %%ebx" : /* <Empty> */ : "r"(ebx));
    __asm__ volatile("mov %0, %%ecx" : /* <Empty> */ : "r"(ecx));
    __asm__ volatile("mov %0, %%edx" : /* <Empty> */ : "r"(edx));
    __asm__ volatile("mov %0, %%eax" : /* <Empty> */ : "r"(eax));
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
    
    if (ret) {
        puts("Process killed.\n", OUTPUT_COLOR);
    } else {
        puts("Failed to kill process.\n", ERROR_COLOR);
    }
}

void syscall_wait(uint32_t pid) {
    syscall(16, pid, 0, 0);
}

void syscall_beep() {
    syscall(17, 0, 0, 0);
}
void syscall_ps(struct ProcessInfo* buffer, uint32_t max_count) {
    syscall(12, (uint32_t)buffer, max_count, 0);
}

void syscall_clear() {
    syscall(9, 0, 0, 0);
}

void syscall_tone(uint32_t freq, uint32_t duration) {
    syscall(20, freq, duration, 0);
}

void init_path() {
    load_persistent_path();
}

// Update fungsi exec untuk mencari di PATH
void exec_program(char* prog_name, int p_argc, char* p_argv[]) {
    struct ProcessCreateRequest req;
    req.argc = p_argc;
    req.argv = p_argv;

    int32_t ret = -1;
    
    // 1. Coba path langsung
    req.executable_path = prog_name;
    ret = syscall_exec(&req);
    
    if (ret > 0) {
        syscall_wait(ret);
        return; 
    }

    // 2. Jika tidak ada slash, cari di PATH
    bool has_slash = false;
    for(size_t i = 0; i < strlen(prog_name); i++) {
        if(prog_name[i] == '/') {
            has_slash = true;
        }
    }

    if (!has_slash) {
        char tmp_path[128];
        for (int i = 0; i < path_count; i++) {
            memset(tmp_path, 0, 128);
            strcpy(tmp_path, path_dirs[i]);
            
            if (path_dirs[i][strlen(path_dirs[i])-1] != '/') {
                strcat(tmp_path, "/");
            }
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

void puts(const char* str, uint8_t color) {
    syscall(6, (uint32_t)str, strlen(str), (uint32_t)color);
}

char getchar() {
    char c = 0;
    syscall(4, (uint32_t)&c, 0, 0);
    return c;
}

void activate_keyboard() {
    syscall(7, 0, 0, 0);
}

int8_t read_file(struct EXT2DriverRequest* req) {
    int8_t retcode = -1;
    syscall(0, (uint32_t)req, (uint32_t)&retcode, 0);
    return retcode;
}

int8_t read_directory(struct EXT2DriverRequest* req) {
    int8_t retcode = -1;
    syscall(1, (uint32_t)req, (uint32_t)&retcode, 0);
    return retcode;
}

int8_t write_file(struct EXT2DriverRequest* req) {
    int8_t retcode = -1;
    syscall(2, (uint32_t)req, (uint32_t)&retcode, 0);
    return retcode;
}

int8_t delete_file(struct EXT2DriverRequest* req) {
    int8_t retcode = -1;
    syscall(3, (uint32_t)req, (uint32_t)&retcode, 0);
    return retcode;
}

uint32_t find_inode(struct EXT2DriverRequest* req) {
    uint32_t inode_num = 0;
    syscall(8, (uint32_t)req, (uint32_t)&inode_num, 0);
    return inode_num;
}

// --- Implementasi Logika Persistence ---

/** * Menyimpan array path_dirs ke file path.cfg di root directory.
 * Format file: "path1\npath2\npath3"
 */
void save_persistent_path() {
    // 1. Hapus file konfigurasi lama jika ada (agar bisa overwrite)
    struct EXT2DriverRequest req_del = {
        .parent_inode = 1, // Root
        .name = PATH_CONFIG_FILE,
        .name_len = strlen(PATH_CONFIG_FILE)
    };
    delete_file(&req_del); // Abaikan error jika file belum ada

    // 2. Susun konten file dari array path_dirs
    char file_content[BLOCK_SIZE]; // Buffer 512 bytes
    memset(file_content, 0, BLOCK_SIZE);
    
    int offset = 0;
    for (int i = 0; i < path_count; i++) {
        int len = strlen(path_dirs[i]);
        if (offset + len + 1 >= BLOCK_SIZE) break; // Buffer penuh
        
        memcpy(file_content + offset, path_dirs[i], len);
        offset += len;
        file_content[offset] = '\n'; // Delimiter
        offset++;
    }

    // 3. Tulis file konfigurasi baru
    struct EXT2DriverRequest req_write = {
        .buf = file_content,
        .name = PATH_CONFIG_FILE,
        .name_len = strlen(PATH_CONFIG_FILE),
        .parent_inode = 1, // Simpan di Root
        .buffer_size = offset // Ukuran data yg ditulis
    };
    
    int8_t ret = write_file(&req_write);
    if (ret != 0) {
        puts("Warning: Failed to save PATH persistence.\n", ERROR_COLOR);
    }
}

/**
 * Membaca path.cfg dan mengisi array path_dirs.
 * Jika file tidak ada, set default ke "/"
 */
void load_persistent_path() {
    uint8_t buffer[BLOCK_SIZE];
    memset(buffer, 0, BLOCK_SIZE);

    struct EXT2DriverRequest req_read = {
        .buf = buffer,
        .name = PATH_CONFIG_FILE,
        .name_len = strlen(PATH_CONFIG_FILE),
        .parent_inode = 1, // Root
        .buffer_size = BLOCK_SIZE
    };

    int8_t ret = read_file(&req_read);

    // Reset path memory
    path_count = 0;
    memset(path_dirs, 0, sizeof(path_dirs));

    if (ret == 0) {
        // File ditemukan, parsing konten (pisahkan dengan newline)
        char* content = (char*)buffer;
        int i = 0;
        int path_idx = 0;
        int char_idx = 0;

        while (content[i] != '\0' && path_idx < MAX_PATH_DIRS) {
            if (content[i] == '\n') {
                path_dirs[path_idx][char_idx] = '\0'; // Null terminate string
                path_idx++;
                char_idx = 0;
            } else {
                if (char_idx < 63) {
                    path_dirs[path_idx][char_idx] = content[i];
                    char_idx++;
                }
            }
            i++;
        }
        path_count = path_idx;
        
        // Handle jika file tidak diakhiri newline
        if (char_idx > 0 && path_count < MAX_PATH_DIRS) {
             path_dirs[path_count][char_idx] = '\0';
             path_count++;
        }

    } else {
        // File tidak ditemukan atau error, gunakan default
        strcpy(path_dirs[0], "/");
        path_count = 1;
        save_persistent_path(); // Buat file default
    }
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
void cmd_shutdown();
void cmd_help();
void cmd_badapple();
void cmd_sh(char* filename);
void cmd_music();
void print_logo();

int copy_recursive(uint32_t src_inode, uint32_t dst_parent_inode, char* dst_name);
void find_recursive(uint32_t current_inode, char* current_path, char* target_name);

const char* BUILTIN_CMDS[] = {
    "ls", "cd", "cat", "mkdir", "rm", "cp", "mv", "find", "grep",
    "clear", "ps", "clock", "kill", "exec", "export", "shutdown", 
    "help", "badapple", "sh", "music", "game"
};

const int BUILTIN_COUNT = 19;
void handle_autocomplete(int* current_idx) {
    if (*current_idx == 0) return;

    int start_pos = *current_idx;
    while(start_pos > 0 && cmd_buffer[start_pos-1] != ' ') {
        start_pos--;
    }
    
    char* partial = &cmd_buffer[start_pos];
    int partial_len = *current_idx - start_pos;
    if (partial_len == 0) return;
    
    if (start_pos == 0) { 
        for (int i = 0; i < BUILTIN_COUNT; i++) {
            const char* cmd = BUILTIN_CMDS[i];
        
            bool match = true;
            int cmd_len = strlen(cmd);
            
            if (cmd_len < partial_len) match = false; 
            else {
                for(int j=0; j<partial_len; j++) {
                    if (cmd[j] != partial[j]) { match = false; break; }
                }
            }

            if (match) {
                char* remaining = (char*)cmd + partial_len;
                int rem_len = strlen(remaining);

                if (*current_idx + rem_len < CMD_BUFFER_SIZE - 1) {
                    puts(remaining, PROMPT_COLOR); 
                    
                    for(int k=0; k<rem_len; k++) {
                        cmd_buffer[*current_idx] = remaining[k];
                        (*current_idx)++;
                    }
                    cmd_buffer[*current_idx] = '\0';
                }
                return; 
            }
        }
    }
    
    struct EXT2DriverRequest ls_req = {
        .buf = dir_list_buf, .name = ".", .name_len = 1,
        .parent_inode = current_inode, .buffer_size = BLOCK_SIZE * 4 
    };
    
    if (read_directory(&ls_req) != 0) return;

    struct EXT2DirectoryEntry* entry = (struct EXT2DirectoryEntry*) dir_list_buf;
    uint32_t offset = 0;
    
    while (offset < ls_req.buffer_size) { 
        if (entry->rec_len == 0) break;

        if (entry->inode != 0) {
            char filename[256];
            memset(filename, 0, 256);
            memcpy(filename, (void*)entry + sizeof(struct EXT2DirectoryEntry), entry->name_len);
            
            bool match = true;
            if (filename[0] == '.') match = false; 

            for(int i=0; i<partial_len; i++) {
                if (filename[i] != partial[i]) { match = false; break; }
            }

            if (match) {
                char* remaining = &filename[partial_len];
                int rem_len = strlen(remaining);
                
                if (rem_len > 0 && *current_idx + rem_len < CMD_BUFFER_SIZE - 1) {
                    puts(remaining, PROMPT_COLOR);
                    for(int k=0; k<rem_len; k++) {
                        cmd_buffer[*current_idx] = remaining[k];
                        (*current_idx)++;
                    }
                    cmd_buffer[*current_idx] = '\0';
                }
                break; 
            }
        }
        offset += entry->rec_len;
        entry = (struct EXT2DirectoryEntry*)(dir_list_buf + offset);
    }
}

void read_command() {
    int i = 0;
    char c;
    memset(cmd_buffer, 0, CMD_BUFFER_SIZE);

    while (i < CMD_BUFFER_SIZE - 1) {
        c = getchar();
        if (c == 0) {
            continue;
        }

        if (c == '\n') {
            cmd_buffer[i] = '\0';
            syscall(5, (uint32_t)'\n', OUTPUT_COLOR, 0);
            syscall_beep();
            return;
        } else if (c == '\b') {
            if (i > 0) {
                i--;
                cmd_buffer[i] = '\0';
                syscall(5, (uint32_t)'\b', OUTPUT_COLOR, 0);
            }
        } else if (c == '\t') { 
            cmd_buffer[i] = '\0'; 
            handle_autocomplete(&i);
        } else {
            cmd_buffer[i] = c;
            syscall(5, (uint32_t)c, OUTPUT_COLOR, 0);
            i++;
        }
    }
    cmd_buffer[i] = '\0';
    syscall(5, (uint32_t)'\n', OUTPUT_COLOR, 0);
}

void parse_command() {
    argc = 0;
    char* token = strtok(cmd_buffer, " ");
    while (token != NULL && argc < MAX_ARGS) {
        argv[argc] = token;
        argc++;
        token = strtok(NULL, " ");
    }
}

void eval_command() {
    if (argc == 0) {
        return;
    }

    if (!strcmp(argv[0], "ls")) {
        cmd_ls();
    }
    else if (!strcmp(argv[0], "cat")) {
        if (argc >= 2) {
            cmd_cat(argv[1]);
        } else {
            puts("Usage: cat <file>\n", ERROR_COLOR);
        }
    }
    else if (!strcmp(argv[0], "cd")) {
        if (argc >= 2) {
            cmd_cd(argv[1]);
        } else {
            puts("Usage: cd <directory>\n", ERROR_COLOR);
        }
    }
    else if (!strcmp(argv[0], "mkdir")) {
        if (argc >= 2) {
            cmd_mkdir(argv[1]);
        } else {
            puts("Usage: mkdir <directory>\n", ERROR_COLOR);
        }
    }
    else if (!strcmp(argv[0], "rm")) {
        if (argc >= 2) {
            cmd_rm(argv[1]);
        } else {
            puts("Usage: rm <file>\n", ERROR_COLOR);
        }
    }
    else if (!strcmp(argv[0], "cp")) {
        if (argc >= 3) {
            cmd_cp(argv[1], argv[2]);
        } else {
            puts("Usage: cp <src> <dst>\n", ERROR_COLOR);
        }
    }
    else if (!strcmp(argv[0], "mv")) {
        if (argc >= 3) {
            cmd_mv(argv[1], argv[2]);
        } else {
            puts("Usage: mv <src> <dst>\n", ERROR_COLOR);
        }
    }
    else if (!strcmp(argv[0], "find")) {
        if (argc >= 2) {
            cmd_find(argv[1]);
        } else {
            puts("Usage: find <name>\n", ERROR_COLOR);
        }
    }
    else if (!strcmp(argv[0], "grep")) {
        if (argc >= 3) {
            cmd_grep(argv[1], argv[2]);
        } else {
            puts("Usage: grep <pattern> <file>\n", ERROR_COLOR);
        }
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
        
        if (pid > 0) {
            puts("Clock started.\n", OUTPUT_COLOR);
        } else {
            puts("Failed to start clock.\n", ERROR_COLOR);
        }
    }
    else if (!strcmp(argv[0], "kill")) {
        if (argc >= 2) {
            uint32_t pid = 0;
            char* s = argv[1];
            while(*s) { 
                pid = pid*10 + (*s - '0'); 
                s++; 
            }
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
    else if (!strcmp(argv[0], "help")) {
        cmd_help();
    }
    else if (!strcmp(argv[0], "badapple")) {
        cmd_badapple();
    }
    else if (!strcmp(argv[0], "donut")) {
        char* donut_argv[] = {"donut"};
        struct ProcessCreateRequest req = {
            .executable_path = "donut",
            .argc = 1,
            .argv = donut_argv
        };
        int32_t pid = syscall_exec(&req);
        
        if (pid > 0) {
            syscall_wait(pid);
            print_logo();
        } else {
            puts("Failed to start donut.\n", ERROR_COLOR);
        }
    }
    else if (!strcmp(argv[0], "sh")) {
        if (argc >= 2) {
            cmd_sh(argv[1]);
        } else {
            puts("Usage: sh <file>\n", ERROR_COLOR);
        }
    }
    else if (!strcmp(argv[0], "export")) {
        cmd_export();
    }
    else if (!strcmp(argv[0], "music")) {
        cmd_music();
    }
    else if (!strcmp(argv[0], "shutdown")) {
        cmd_shutdown();
    }
    else {
        puts("Unknown command: ", ERROR_COLOR);
        puts(argv[0], ERROR_COLOR);
        puts("\n", ERROR_COLOR);
    }
}

void print_logo() {
    puts("\n", OUTPUT_COLOR);
    puts("   __                           ______    ______   __ \n", DIR_COLOR);
    puts("  |  \\                         /      \\  /      \\ |  \\\n", DIR_COLOR);
    puts(" _| $$_     ______    ______  |  $$$$$$\\|  $$$$$$\\| $$\n", DIR_COLOR);
    puts("|   $$ \\   |      \\  /      \\ | $$  | $$| $$___\\$$| $$\n", DIR_COLOR);
    puts(" \\$$$$$$    \\$$$$$$\\|  $$$$$$\\| $$  | $$ \\$$    \\ | $$\n", DIR_COLOR);
    puts("  | $$ __  /      $$| $$  | $$| $$  | $$ _\\$$$$$$\\ \\$$\n", DIR_COLOR);
    puts("  | $$|  \\|  $$$$$$$| $$__/ $$| $$__/ $$|  \\__| $$ __ \n", DIR_COLOR);
    puts("   \\$$  $$ \\$$    $$| $$    $$ \\$$    $$ \\$$    $$|  \\\n", DIR_COLOR);
    puts("    \\$$$$   \\$$$$$$$| $$$$$$$   \\$$$$$$   \\$$$$$$  \\$$\n", DIR_COLOR);
    puts("                    | $$                              \n", DIR_COLOR);
    puts("                    | $$                              \n", DIR_COLOR);
    puts("                     \\$$                              \n", DIR_COLOR);
    puts("\n", OUTPUT_COLOR);
    puts("\n", OUTPUT_COLOR);
    puts("\n", OUTPUT_COLOR);
    puts("Welcome back! Type 'help' to see commands.\n", HEADER_COLOR);
    puts("-----------------------------------------\n", 0x08);
}

int main(void) {
    activate_keyboard();
    init_path();
    
    // UI Banner Start
    cmd_clear();

    while (true) {
        // UI Prompt Warna-warni
        puts(PROMPT_STR, PROMPT_COLOR);
        puts(":", SEPARATOR_COLOR);
        puts(current_path_str, PATH_COLOR);
        puts("$ ", SEPARATOR_COLOR);

        read_command();
        parse_command();
        eval_command();
    }
    return 0;
}

// TASK C: HELP COMMAND
void cmd_help() {
    puts("\n--- Available Commands ---\n", HEADER_COLOR);
    puts("Filesystem:\n", DIR_COLOR);
    puts("  ls              - List contents\n", OUTPUT_COLOR);
    puts("  cd <dir>        - Change directory\n", OUTPUT_COLOR);
    puts("  mkdir <dir>     - Create directory\n", OUTPUT_COLOR);
    puts("  cat <file>      - Show file content\n", OUTPUT_COLOR);
    puts("  rm <name>       - Remove file/dir\n", OUTPUT_COLOR);
    puts("  cp <src> <dst>  - Copy file/dir\n", OUTPUT_COLOR);
    puts("  mv <src> <dst>  - Move/Rename\n", OUTPUT_COLOR);
    puts("  find <name>     - Search recursively\n", OUTPUT_COLOR);
    puts("  grep <pat> <f>  - Search text in file\n", OUTPUT_COLOR);
    
    puts("\nSystem:\n", DIR_COLOR);
    puts("  ps              - List processes\n", OUTPUT_COLOR);
    puts("  kill <pid>      - Kill process\n", OUTPUT_COLOR);
    puts("  exec <prog>     - Execute program\n", OUTPUT_COLOR);
    puts("  export          - Manage PATH (add/rm/list)\n", OUTPUT_COLOR);
    puts("  sh <file>       - Run shell script\n", OUTPUT_COLOR);
    puts("  clear           - Clear screen\n", OUTPUT_COLOR);
    puts("  shutdown        - Turn off system\n", OUTPUT_COLOR);
    
    puts("\nSpecial:\n", DIR_COLOR);
    puts("  badapple, donut - Play animation\n", OUTPUT_COLOR);
    puts("  music           - Play Imperial March\n", OUTPUT_COLOR);
    puts("  exec game       - Play 'Tebak Angka' Game\n", OUTPUT_COLOR);
    puts("\n", OUTPUT_COLOR);
}

void cmd_badapple() {
    cmd_clear();
    char frame[25 * 80];
    int offset = 0;
    
    // Play loop (about 300 frames)
    for (int f = 0; f < 300; f++) {
        // Clear buffer manual
        for (int i = 0; i < 25 * 80; i++) {
            frame[i] = ' ';
        }
        
        // Render Wave
        for (int x = 0; x < 80; x++) {
            int y1 = 12 + ( (x + offset) % 20 < 10 ? 4 : -4 );
            int y2 = 12 + ( (x + offset + 5) % 16 < 8 ? 2 : -2 );
            
            if (y1 >= 0 && y1 < 25) {
                frame[y1 * 80 + x] = '#';
            }
            if (y2 >= 0 && y2 < 25) {
                frame[y2 * 80 + x] = '*';
            }
        }

        syscall_clear(); 
        // Print per baris (frame buffer size 80 char)
        for (int r = 0; r < 25; r++) {
            char line[81];
            memcpy(line, &frame[r*80], 80);
            line[80] = '\0';
            puts(line, 0x0F); 
        }

        // Delay loop
        for(volatile int d = 0; d < 200000; d++); 
        offset++;
    }
    cmd_clear();
    puts("Animation Finished.\n", HEADER_COLOR);
}
void cmd_sh(char* filename) {
    uint8_t script_buffer[BLOCK_SIZE * 16]; 
    struct EXT2DriverRequest req = {
        .buf = script_buffer,
        .name = filename,
        .name_len = strlen(filename),
        .parent_inode = current_inode,
        .buffer_size = BLOCK_SIZE * 16
    };
    
    if (read_file(&req) != 0) {
        puts("sh: script file not found\n", ERROR_COLOR);
        return;
    }
    char* script_content = (char*)script_buffer;
    int len = strlen(script_content);
    int line_start = 0;

    for (int i = 0; i <= len; i++) {
        if (script_content[i] == '\n' || script_content[i] == '\0') {
            int line_len = i - line_start;
            
            if (line_len > 0) {
                memset(cmd_buffer, 0, CMD_BUFFER_SIZE);
                if (line_len >= CMD_BUFFER_SIZE) {
                    line_len = CMD_BUFFER_SIZE - 1;
                }
                
                memcpy(cmd_buffer, &script_content[line_start], line_len);
                cmd_buffer[line_len] = '\0';

                int l = strlen(cmd_buffer);
                if (l > 0 && cmd_buffer[l-1] == '\r') {
                    cmd_buffer[l-1] = '\0';
                }

                puts("+ ", 0x08); 
                puts(cmd_buffer, 0x08);
                puts("\n", 0x08);

                parse_command();
                eval_command();
            }
            line_start = i + 1;
        }
    }
}


void cmd_ls() {
    uint8_t dir_buffer[BLOCK_SIZE * 4]; 
    struct EXT2DriverRequest ls_req = {
        .buf = dir_buffer, .name = ".", .name_len = 1,
        .parent_inode = current_inode, .buffer_size = BLOCK_SIZE * 4
    };

    int8_t ret = read_directory(&ls_req);
    
    if (ret != 0) {
        puts("ls: cannot read directory\n", ERROR_COLOR);
        return;
    }

    uint32_t offset = 0;
    struct EXT2DirectoryEntry* entry = (struct EXT2DirectoryEntry*) dir_buffer;
    
    // Header Table (UI Improvement)
    puts("Type    | Name\n", HEADER_COLOR);
    puts("--------|--------------------\n", 0x08);

    while (offset < BLOCK_SIZE) {
        if (entry->inode == 0) {
            offset += entry->rec_len;
            entry = (struct EXT2DirectoryEntry*)(dir_buffer + offset);
            continue;
        }

        char filename[256];
        memset(filename, 0, 256);
        memcpy(filename, (void*)entry + sizeof(struct EXT2DirectoryEntry), entry->name_len);
        
        if (entry->file_type == EXT2_FT_DIR) {
            puts("DIR     | ", DIR_COLOR); 
            puts(filename, DIR_COLOR);
        } else {
            puts("FILE    | ", OUTPUT_COLOR);
            puts(filename, OUTPUT_COLOR);
        }
        puts("\n", OUTPUT_COLOR);

        offset += entry->rec_len;
        if (entry->rec_len == 0) break;
        entry = (struct EXT2DirectoryEntry*)(dir_buffer + offset);
    }
    puts("\n", OUTPUT_COLOR);
}

void cmd_cat(char* filename) {
    uint8_t file_buffer[BLOCK_SIZE * 8];
    memset(file_buffer, 0, BLOCK_SIZE * 8);
    struct EXT2DriverRequest req = {
        .buf = file_buffer, .name = filename, .name_len = strlen(filename),
        .parent_inode = current_inode, .buffer_size = BLOCK_SIZE * 8 - 1
    };
    
    int8_t ret = read_file(&req);
    
    if (ret == 1) {
        puts("cat: '", ERROR_COLOR); 
        puts(filename, ERROR_COLOR); 
        puts("' is a directory\n", ERROR_COLOR);
    } else if (ret == 3) {
        puts("cat: file not found\n", ERROR_COLOR);
    } else if (ret != 0) {
        puts("cat: error reading file\n", ERROR_COLOR);
    } else {
        puts((char*)file_buffer, OUTPUT_COLOR);
        puts("\n", OUTPUT_COLOR);
    }
}

void cmd_cd(char* dirname) {
    // Handle '..' : go to parent directory (stay at root if already there)
    if (!strcmp(dirname, "..")) {
        if (current_inode == 1) return; // already at root

        uint32_t parent_inode = find_inode(&(struct EXT2DriverRequest){
            .parent_inode = current_inode,
            .name = "..",
            .name_len = 2
        });

        if (parent_inode == 0) {
            // Fallback: if lookup failed, do not change state
            puts("cd: failed to find parent\n", ERROR_COLOR);
            return;
        }

        current_inode = parent_inode;

        // Trim last component from current_path_str
        size_t len = strlen(current_path_str);
        if (len > 1) {
            // Remove trailing slash if any (except root)
            if (current_path_str[len - 1] == '/' && len > 1) {
                current_path_str[len - 1] = '\0';
                len--;
            }

            // Find last '/'
            while (len > 0 && current_path_str[len - 1] != '/') {
                len--;
            }

            if (len == 0) {
                strcpy(current_path_str, "/");
            } else if (len == 1) {
                current_path_str[1] = '\0';
            } else {
                current_path_str[len - 1] = '\0'; // keep trailing slash trimmed
            }
        }
        return;
    }
    // Handle '.'
    if (!strcmp(dirname, ".")) return;

    struct EXT2DriverRequest req = {0};
    req.parent_inode = current_inode;
    req.name = dirname;
    req.name_len = strlen(dirname);

    uint32_t new_inode = find_inode(&req);

    if (new_inode == 0) {
        puts("cd: directory not found\n", ERROR_COLOR);
        return;
    }

    uint8_t dummy_buf[1];
    req.buf = dummy_buf; req.buffer_size = 1;

    int8_t ret = read_directory(&req);

    if (ret == 1) {
        puts("cd: not a directory\n", ERROR_COLOR);
    } else if (ret == 0 || ret == 2) {
        current_inode = new_inode;
        
        // Update UI Path string (Simplified: just append)
        if (strcmp(current_path_str, "/") != 0) {
            strcat(current_path_str, "/");
        }
        strcat(current_path_str, dirname);
    } else {
        puts("cd: read error\n", ERROR_COLOR);
    }
}

void cmd_mkdir(char* dirname) {
    struct EXT2DriverRequest req = {0};
    req.parent_inode = current_inode;
    req.name = dirname;
    req.name_len = strlen(dirname);
    req.buffer_size = 0; 
    int8_t ret = write_file(&req);
    
    if (ret == 1) {
        puts("mkdir: directory already exists\n", ERROR_COLOR);
    } else if (ret != 0) {
        puts("mkdir: an error occurred\n", ERROR_COLOR);
    }
}

void cmd_rm(char* filename) {
    struct EXT2DriverRequest req = {0};
    req.parent_inode = current_inode;
    req.name = filename;
    req.name_len = strlen(filename);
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
        if (next_inode == 0) return 0;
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
                    if (src_path[k] == '/') { 
                        s_idx = k; 
                        break; 
                    }
                }
                strcpy(final_name, src_path + s_idx + 1);
            }
        }
    }
}

int cmd_cp(char* src, char* dst) {
    char src_filename[256];
    uint32_t src_parent_inode;
    char src_path_copy[256];
    strcpy(src_path_copy, src);

    int slash_idx = -1;
    for(int i = strlen(src) - 1; i >= 0; i--) {
        if (src[i] == '/') { 
            slash_idx = i; 
            break; 
        }
    }

    if (slash_idx != -1) {
        if (slash_idx == 0) {
            src_parent_inode = 1;
        } else {
            src_path_copy[slash_idx] = '\0';
            src_parent_inode = resolve_path(src_path_copy);
        }
        strcpy(src_filename, src + slash_idx + 1);
    } else {
        src_parent_inode = current_inode;
        strcpy(src_filename, src);
    }

    if (src_parent_inode == 0) {
        puts("cp: source directory not found\n", ERROR_COLOR);
        return -1;
    }

    struct EXT2DriverRequest req_src = {
        .name = src_filename, .name_len = strlen(src_filename), .parent_inode = src_parent_inode
    };
    uint32_t src_inode = find_inode(&req_src);
    if (src_inode == 0) {
        puts("cp: source file not found\n", ERROR_COLOR);
        return -1;
    }

    uint32_t dst_parent_inode;
    char dst_filename[256];
    resolve_destination(src, dst, &dst_parent_inode, dst_filename);
    
    if (dst_parent_inode == 0) {
        puts("cp: destination directory not found\n", ERROR_COLOR);
        return -1;
    }

    uint8_t dummy[1];
    struct EXT2DriverRequest req_type = {
        .buf = dummy, .name = src_filename, .name_len = strlen(src_filename), 
        .parent_inode = src_parent_inode, .buffer_size = 1
    };
    int8_t ret = read_directory(&req_type);

    if (ret == 1) { 
        uint8_t buf[BLOCK_SIZE * 8];
        memset(buf, 0, sizeof(buf));
        req_type.buf = buf;
        req_type.buffer_size = sizeof(buf);
        
        if (read_file(&req_type) == 0) {
            struct EXT2DriverRequest req_write = {
                .buf = buf, .name = dst_filename, .name_len = strlen(dst_filename),
                .parent_inode = dst_parent_inode, .buffer_size = strlen((char*)buf)
            };
            if (write_file(&req_write) != 0) {
                puts("cp: error writing\n", ERROR_COLOR);
                return -1;
            }
        } else {
            puts("cp: error reading source\n", ERROR_COLOR);
            return -1;
        }
    } else { 
        if (copy_recursive(src_inode, dst_parent_inode, dst_filename) != 0) return -1;
    }
    return 0;
}

void cmd_mv(char* src, char* dst) {
    if (cmd_cp(src, dst) == 0) {
        cmd_rm(src);
    } else {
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
                    puts(current_path, PATH_COLOR);
                    puts(name, PATH_COLOR);
                    puts("\n", OUTPUT_COLOR);
                }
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
    puts("Searching for: ", OUTPUT_COLOR);
    puts(filename, OUTPUT_COLOR);
    puts("\n", OUTPUT_COLOR);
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
        puts("grep: file not found\n", ERROR_COLOR);
        return;
    }

    char* content = (char*)buf;
    char* line = strtok(content, "\n");
    while (line != NULL) {
        // Simple substring check
        char* ptr = line;
        char* pat = pattern;
        bool match = false;
        while(*ptr) {
            char* p1 = ptr; char* p2 = pat;
            while(*p1 && *p2 && (*p1 == *p2)) { 
                p1++; 
                p2++; 
            }
            if(!*p2) { 
                match = true; 
                break; 
            }
            ptr++;
        }
        
        if (match) {
            puts(line, OUTPUT_COLOR);
            puts("\n", OUTPUT_COLOR);
        }
        line = strtok(NULL, "\n");
    }
}

void cmd_clear() {
    syscall_clear();
    print_logo();
}

void cmd_ps() {
    struct ProcessInfo procs[16];
    memset(procs, 0, sizeof(procs));
    syscall_ps(procs, 16);

    puts("PID  | State      | Name\n", HEADER_COLOR);
    puts("-----|------------|----------------\n", 0x08);

    for (int i = 0; i < 16; i++) {
        if (procs[i].pid == 0) {
            continue;
        }
        
        // Print PID
        char pid_str[16];
        int temp = procs[i].pid;
        int idx = 0;

        if (temp == 0) {
            pid_str[idx++] = '0';
        }

        while (temp > 0) {
            pid_str[idx++] = (temp % 10) + '0';
            temp /= 10;
        }

        for (int j = 0; j < idx / 2; j++) {
            char t = pid_str[j];
            pid_str[j] = pid_str[idx - 1 - j];
            pid_str[idx - 1 - j] = t;
        }
        
        pid_str[idx] = '\0';
        puts(pid_str, OUTPUT_COLOR);

        if (procs[i].pid < 10) {
            puts("    | ", OUTPUT_COLOR);
        } else {
            puts("   | ", OUTPUT_COLOR);
        }

        switch (procs[i].state) {
            case 0:
                puts("READY      | ", OUTPUT_COLOR);
                break;
            case 1:
                puts("RUNNING    | ", 0x0A);
                break;
            case 2:
                puts("BLOCKED    | ", ERROR_COLOR);
                break;
            default:
                puts("UNKNOWN    | ", ERROR_COLOR);
                break;
        }
        
        puts(procs[i].name, OUTPUT_COLOR);
        puts("\n", OUTPUT_COLOR);
    }
}

// --- Implementasi Command export ---
// Usage: 
//   export list
//   export add /folder_baru
//   export rm /folder_lama
void cmd_export() {
    if (argc < 2) {
        puts("Usage:\n", OUTPUT_COLOR);
        puts("  export list       - Show current PATH\n", OUTPUT_COLOR);
        puts("  export add <path> - Add directory to PATH\n", OUTPUT_COLOR);
        puts("  export rm <path>  - Remove directory from PATH\n", OUTPUT_COLOR);
        return;
    }

    if (strcmp(argv[1], "list") == 0) {
        puts("Current PATH:\n", DIR_COLOR);
        for (int i = 0; i < path_count; i++) {
            puts("  ", PATH_COLOR);
            puts(path_dirs[i], PATH_COLOR);
            puts("\n", PATH_COLOR);
        }
    } 
    else if (strcmp(argv[1], "add") == 0) {
        if (argc < 3) {
            puts("Usage: export add <path>\n", ERROR_COLOR);
            return;
        }
        if (path_count >= MAX_PATH_DIRS) {
            puts("Error: PATH limit reached.\n", ERROR_COLOR);
            return;
        }
        
        // Cek duplikasi
        for (int i = 0; i < path_count; i++) {
            if (strcmp(path_dirs[i], argv[2]) == 0) {
                puts("Path already exists.\n", ERROR_COLOR);
                return;
            }
        }

        // Tambahkan path
        memset(path_dirs[path_count], 0, 64);
        strcpy(path_dirs[path_count], argv[2]);
        path_count++;
        
        save_persistent_path();
        puts("Path added and saved.\n", DIR_COLOR);
    }
    else if (strcmp(argv[1], "rm") == 0) {
        if (argc < 3) {
            puts("Usage: export rm <path>\n", ERROR_COLOR);
            return;
        }

        int found_idx = -1;
        for (int i = 0; i < path_count; i++) {
            if (strcmp(path_dirs[i], argv[2]) == 0) {
                found_idx = i;
                break;
            }
        }

        if (found_idx != -1) {
            // Geser array untuk menutup lubang
            for (int i = found_idx; i < path_count - 1; i++) {
                strcpy(path_dirs[i], path_dirs[i+1]);
            }
            memset(path_dirs[path_count-1], 0, 64);
            path_count--;
            
            save_persistent_path(); // SIMPAN KE DISK
            puts("Path removed and saved.\n", DIR_COLOR);
        } else {
            puts("Path not found.\n", ERROR_COLOR);
        }
    } else {
        puts("Unknown export command.\n", ERROR_COLOR);
    }
}

void cmd_music() {
    puts("Playing Imperial March...\n", 0x0E);

    // Format: {Frekuensi, Durasi}
    // Durasi di-scale dikit (x0.625) biar pas sama tempo OS
    uint32_t song[][2] = {
        // --- Intro ---
        {NOTE_A4, 500}, {0, 5},
        {NOTE_A4, 500}, {0, 5},
        {NOTE_A4, 500}, {0, 10},
        
        {NOTE_F4, 190}, 
        {NOTE_C5, 170}, 
        {NOTE_A4, 500}, 
        
        {NOTE_F4, 190},
        {NOTE_C5, 170},
        {NOTE_A4, 800}, {0, 10},

        // --- High Part ---
        {NOTE_E5, 440},
        {NOTE_E5, 440},
        {NOTE_E5, 440}, {0, 10},
        
        {NOTE_F5, 220}, 
        {NOTE_D5, 190}, 
        {NOTE_A4, 440}, 
        
        {NOTE_F4, 190}, 
        {NOTE_C5, 190}, 
        {NOTE_A4, 800}, {0, 10},

        // --- Bridge ---
        {NOTE_A5, 190}, {0, 5}, 
        {NOTE_D5, 500}, {0, 5}, 
        {NOTE_A5, 190},         
        
        {NOTE_AS5, 500}, {0, 5}, 
        {NOTE_A5, 500}, {0, 5},  
        
        {NOTE_F5, 190},          
        {NOTE_C6, 170},          
        
        {NOTE_A5, 500},          
        {NOTE_F5, 190},          
        {NOTE_C6, 170},          
        {NOTE_A5, 800}, {0, 10}, 

        {0, 0}
    };

    for (int repeat = 0; repeat < 2; repeat++) {
        
        if (repeat > 0) {
            for (volatile int d = 0; d < 5000000; d++);
        }

        int i = 0;
        while (song[i][1] != 0) { // Loop sampai durasi 0 (akhir array)
            uint32_t freq = song[i][0];
            uint32_t dur = song[i][1];

            if (freq == 0) {
                // Istirahat (Delay tanpa suara)
                syscall_tone(0, dur);
            } else {
                syscall_tone(freq, dur);
            }
            
            for (volatile int d = 0; d < 80000; d++); 
            
            i++;
        }
    }

    puts("Music finished.\n", 0x07);
}

void sleep_frames(uint32_t count) {
    for (uint32_t i = 0; i < count * 3700000; i++) {
        __asm__ volatile("nop");
    }
}

void syscall_framebuffer_write(uint8_t* buffer) {
    syscall(19, (uint32_t)buffer, 0, 0);
}

void cmd_badapple() {
    char filename[8];
    int part_index = 0;
    bool is_running = true;

    cmd_clear();

    static uint8_t vga_buffer[VGA_WIDTH * VGA_HEIGHT * 2];
    
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        vga_buffer[i * 2] = ' ';
        vga_buffer[i * 2 + 1] = 0x00; // Hitam penuh
    }

    int fb_idx = 0;       
    int line_count = 0;   
    int col_counter = 0;  

    while (is_running) {
        filename[0] = 'b';
        filename[1] = 'a';
        filename[2] = '0' + (part_index / 100);
        filename[3] = '0' + ((part_index / 10) % 10);
        filename[4] = '0' + (part_index % 10);
        filename[5] = '\0';

        memset(fs_buffer, 0, BIG_BUFFER_SIZE);

        struct EXT2DriverRequest req = {
            .buf = fs_buffer,
            .name = filename,
            .name_len = 5,
            .parent_inode = 1,
            .buffer_size = BIG_BUFFER_SIZE - 1
        };

        int8_t ret = read_file(&req);
        
        if (ret != 0) {
            puts("\nVideo stopped/ended at file: ", HEADER_COLOR);
            puts(filename, HEADER_COLOR);
            puts("\n", HEADER_COLOR);
            break; 
        }

        char* content = (char*)fs_buffer;
        int len = strlen(content); 

        if (len == 0) {
            puts("\n[DEBUG] Warning: File found but EMPTY: ", 0x0C);
            puts(filename, 0x0C);
            puts(". Check your inserter.\n", 0x0C);
            part_index++;
            continue; 
        }

        for (int i = 0; i < len; i++) {
            char c = content[i];

            if (c == '\r') continue;

            if (c == '\n') {
                while (col_counter < VGA_WIDTH) {
                    if (fb_idx < VGA_WIDTH * VGA_HEIGHT) {
                        vga_buffer[fb_idx * 2] = ' ';      
                        vga_buffer[fb_idx * 2 + 1] = 0x00; 
                        fb_idx++;
                    }
                    col_counter++;
                }
                
                col_counter = 0;
                line_count++;
            
            } else {
                if (col_counter < VGA_WIDTH) {
                    if (fb_idx < VGA_WIDTH * VGA_HEIGHT) {
                        vga_buffer[fb_idx * 2] = c;
                        
                        if (c != ' ') 
                            vga_buffer[fb_idx * 2 + 1] = 0x0F; 
                        else 
                            vga_buffer[fb_idx * 2 + 1] = 0x00; 
                        
                        fb_idx++;
                    }
                }
                col_counter++;
            }

            if (line_count >= VGA_HEIGHT) {
                syscall_framebuffer_write(vga_buffer);
                
                sleep_frames(1); 
                
                line_count = 0;
                fb_idx = 0;
                col_counter = 0;
            }
        }
        
        if (line_count > 0 || col_counter > 0) {
            while (fb_idx < VGA_WIDTH * VGA_HEIGHT) {
                vga_buffer[fb_idx * 2] = ' ';
                vga_buffer[fb_idx * 2 + 1] = 0x00;
                fb_idx++;
            }
            syscall_framebuffer_write(vga_buffer);
            sleep_frames(1);
            
            line_count = 0;
            fb_idx = 0;
            col_counter = 0;
        }

        part_index++;
    }

    puts("Bad Apple ended.\n", HEADER_COLOR);
}

void cmd_shutdown() {
    puts("System Shutdown...\n", 0x0C);
    syscall(18, 0, 0, 0);
}

