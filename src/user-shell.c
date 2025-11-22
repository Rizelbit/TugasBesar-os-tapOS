#include <stdint.h>
#include "header/filesystem/ext2.h"
#include "header/driver/disk.h"
#include "header/stdlib/string.h"

#define CMD_BUFFER_SIZE 256
#define MAX_ARGS 16
#define PROMPT_COLOR 0x0A
#define DEFAULT_COLOR 0x0F
#define ERROR_COLOR 0x0C
#define DIR_COLOR 0x0B

void syscall(uint32_t eax, uint32_t ebx, uint32_t ecx, uint32_t edx) {
    __asm__ volatile("mov %0, %%ebx" : : "r"(ebx));
    __asm__ volatile("mov %0, %%ecx" : : "r"(ecx));
    __asm__ volatile("mov %0, %%edx" : : "r"(edx));
    __asm__ volatile("mov %0, %%eax" : : "r"(eax));
    __asm__ volatile("int $0x30");
}

void puts(const char* str, uint8_t color) {
    syscall(6, (uint32_t)str, strlen(str), color);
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
    int8_t ret = -1;
    syscall(0, (uint32_t)req, (uint32_t)&ret, 0);
    return ret;
}

int8_t read_directory(struct EXT2DriverRequest* req) {
    int8_t ret = -1;
    syscall(1, (uint32_t)req, (uint32_t)&ret, 0);
    return ret;
}

int8_t write_file(struct EXT2DriverRequest* req) {
    int8_t ret = -1;
    syscall(2, (uint32_t)req, (uint32_t)&ret, 0);
    return ret;
}

int8_t delete_file(struct EXT2DriverRequest* req) {
    int8_t ret = -1;
    syscall(3, (uint32_t)req, (uint32_t)&ret, 0);
    return ret;
}

uint32_t find_inode(struct EXT2DriverRequest* req) {
    uint32_t inode = 0;
    syscall(8, (uint32_t)req, (uint32_t)&inode, 0);
    return inode;
}

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
// SYS CALL: Add/remove directory entry (mv UNIX-like)
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
int8_t syscall_add_entry(uint32_t parent, uint32_t child,
                         const char* name, uint8_t len, uint8_t type)
{
    struct {
        uint32_t parent_inode;
        uint32_t child_inode;
        const char* name;
        uint8_t name_len;
        uint8_t type;
    } args = { parent, child, name, len, type };

    int8_t ret = -1;
    syscall(9, (uint32_t)&args, (uint32_t)&ret, 0);
    return ret;
}

int8_t syscall_remove_entry(uint32_t parent, const char* name, uint8_t len)
{
    struct {
        uint32_t parent_inode;
        const char* name;
        uint8_t name_len;
    } args = { parent, name, len };

    int8_t ret = -1;
    syscall(10, (uint32_t)&args, (uint32_t)&ret, 0);
    return ret;
}

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
// SHELL STATE
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
char cmd_buffer[CMD_BUFFER_SIZE];
char* argv[MAX_ARGS];
int argc;
uint32_t current_inode = 1;

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
// INPUT HANDLING
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
void read_command() {
    int i = 0;
    char c;
    memset(cmd_buffer, 0, CMD_BUFFER_SIZE);

    while (i < CMD_BUFFER_SIZE - 1) {
        c = getchar();
        if (c == 0) continue;

        if (c == '\n') {
            syscall(5, '\n', DEFAULT_COLOR, 0);
            cmd_buffer[i] = 0;
            return;
        }
        else if (c == '\b') {
            if (i > 0) {
                i--;
                cmd_buffer[i] = 0;
                syscall(5, '\b', DEFAULT_COLOR, 0);
            }
        }
        else {
            cmd_buffer[i++] = c;
            syscall(5, c, DEFAULT_COLOR, 0);
        }
    }
}

void parse_command() {
    argc = 0;
    char* token = strtok(cmd_buffer, " ");
    while (token && argc < MAX_ARGS) {
        argv[argc++] = token;
        token = strtok(NULL, " ");
    }
}

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
// COMMAND: ls
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
void cmd_ls() {
    uint8_t buf[BLOCK_SIZE * 4];

    struct EXT2DriverRequest req = {
        .buf = buf,
        .name = ".",
        .name_len = 1,
        .parent_inode = current_inode,
        .buffer_size = sizeof(buf)
    };

    if (read_directory(&req) != 0) {
        puts("ls: cannot read directory\n", ERROR_COLOR);
        return;
    }

    uint32_t off = 0;
    struct EXT2DirectoryEntry* e = (struct EXT2DirectoryEntry*)buf;

    while (off < BLOCK_SIZE) {
        if (e->inode != 0) {
            char name[256] = {0};
            memcpy(name, (void*)e + sizeof(struct EXT2DirectoryEntry), e->name_len);

            puts(name, DEFAULT_COLOR);
            if (e->file_type == EXT2_FT_DIR) puts("/", DIR_COLOR);
            puts("  ", DEFAULT_COLOR);
        }

        off += e->rec_len;
        e = (struct EXT2DirectoryEntry*)(buf + off);
    }

    puts("\n", DEFAULT_COLOR);
}

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
// COMMAND: cat
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
void cmd_cat(char* fname) {
    uint8_t buf[BLOCK_SIZE * 8];
    memset(buf, 0, sizeof(buf));

    struct EXT2DriverRequest req = {
        .buf = buf,
        .name = fname,
        .name_len = strlen(fname),
        .parent_inode = current_inode,
        .buffer_size = sizeof(buf)-1
    };

    int8_t ret = read_file(&req);
    if (ret != 0) {
        puts("cat: cannot read file\n", ERROR_COLOR);
        return;
    }

    puts((char*)buf, DEFAULT_COLOR);
    puts("\n", DEFAULT_COLOR);
}

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
// COMMAND: cd
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
void cmd_cd(char* dirname) {
    struct EXT2DriverRequest req = {
        .buf = NULL,
        .name = dirname,
        .name_len = strlen(dirname),
        .parent_inode = current_inode
    };

    uint32_t ino = find_inode(&req);
    if (ino == 0) {
        puts("cd: directory not found\n", ERROR_COLOR);
        return;
    }

    uint8_t test[1];
    req.buf = test;
    req.buffer_size = 1;

    if (read_directory(&req) != 0) {
        puts("cd: not a directory\n", ERROR_COLOR);
        return;
    }

    current_inode = ino;
}

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
// COMMAND: mkdir
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
void cmd_mkdir(char* dname) {
    struct EXT2DriverRequest req = {
        .buf = NULL,
        .name = dname,
        .name_len = strlen(dname),
        .parent_inode = current_inode,
        .buffer_size = 0
    };

    if (write_file(&req) != 0)
        puts("mkdir: cannot create folder\n", ERROR_COLOR);
}

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
// COMMAND: rm
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
void cmd_rm(char* fname) {
    struct EXT2DriverRequest req = {
        .buf = NULL,
        .name = fname,
        .name_len = strlen(fname),
        .parent_inode = current_inode
    };

    if (delete_file(&req) != 0)
        puts("rm: cannot delete\n", ERROR_COLOR);
}

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
// COMMAND: cp
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
void cmd_cp(char* src, char* dst) {
    uint8_t buf[BLOCK_SIZE * 16];
    memset(buf, 0, sizeof(buf));

    struct EXT2DriverRequest r = {
        .buf = buf,
        .name = src,
        .name_len = strlen(src),
        .parent_inode = current_inode,
        .buffer_size = sizeof(buf)
    };

    if (read_file(&r) != 0) {
        puts("cp: cannot read source\n", ERROR_COLOR);
        return;
    }

    struct EXT2DriverRequest w = {
        .buf = buf,
        .name = dst,
        .name_len = strlen(dst),
        .parent_inode = current_inode,
        .buffer_size = strlen((char*)buf)
    };

    if (write_file(&w) != 0)
        puts("cp: cannot write\n", ERROR_COLOR);
}

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
// COMMAND: mv (UNIX-METADATA)
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
void cmd_mv(char* src, char* dst) {
    struct EXT2DriverRequest req = {
        .buf = NULL,
        .name = src,
        .name_len = strlen(src),
        .parent_inode = current_inode
    };

    uint32_t ino = find_inode(&req);
    if (ino == 0) {
        puts("mv: source not found\n", ERROR_COLOR);
        return;
    }

    if (syscall_add_entry(current_inode, ino, dst, strlen(dst), EXT2_FT_REG_FILE) != 0) {
        puts("mv: cannot create new entry\n", ERROR_COLOR);
        return;
    }

    syscall_remove_entry(current_inode, src, strlen(src));
}

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
// COMMAND: find (DFS)
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
void dfs_find(uint32_t inode, char* target, char* path) {
    uint8_t buf[BLOCK_SIZE * 4];

    struct EXT2DriverRequest req = {
        .buf = buf,
        .name = ".",
        .name_len = 1,
        .parent_inode = inode,
        .buffer_size = sizeof(buf)
    };

    if (read_directory(&req) != 0) return;

    uint32_t off = 0;
    struct EXT2DirectoryEntry* e = (struct EXT2DirectoryEntry*)buf;

    while (off < BLOCK_SIZE) {
        if (e->inode != 0) {
            char name[256] = {0};
            memcpy(name, (void*)e + sizeof(struct EXT2DirectoryEntry), e->name_len);

            if (strcmp(name, target) == 0) {
                puts(path, DEFAULT_COLOR);
                puts("/", DEFAULT_COLOR);
                puts(name, DEFAULT_COLOR);
                puts("\n", DEFAULT_COLOR);
            }

            if (e->file_type == EXT2_FT_DIR &&
                strcmp(name, ".") != 0 &&
                strcmp(name, "..") != 0)
            {
                char np[256];
                memset(np, 0, sizeof(np));
                strcpy(np, path);
                strcat(np, "/");
                strcat(np, name);
                dfs_find(e->inode, target, np);
            }
        }

        off += e->rec_len;
        e = (struct EXT2DirectoryEntry*)(buf + off);
    }
}

void cmd_find(char* name) {
    dfs_find(1, name, "");
}

// Helper sederhana pengganti strstr: cek apakah `pat` muncul di `text`
static int str_contains(const char *text, const char *pat) {
    uint32_t n = strlen(text);
    uint32_t m = strlen(pat);

    if (m == 0)
        return 1;
    if (m > n)
        return 0;

    for (uint32_t i = 0; i <= n - m; i++) {
        uint32_t j = 0;
        while (j < m && text[i + j] == pat[j]) {
            j++;
        }
        if (j == m) {
            return 1;   // ketemu
        }
    }
    return 0;           // tidak ketemu
}

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
// COMMAND: grep
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
void cmd_grep() {
    if (argc < 3) {
        puts("Usage: grep <pattern> <file>\n", ERROR_COLOR);
        return;
    }

    const char *pat = argv[1];
    const char *filename = argv[2];

    // buffer file (boleh sesuaikan ukuran dengan implementasimu)
    char buf[BLOCK_SIZE * 4];
    struct EXT2DriverRequest req = {
        .buf         = buf,
        .buffer_size = sizeof(buf),
        .parent_inode= current_inode,
        .name        = (char*)filename,
        .name_len    = strlen(filename),
    };

    int8_t ret = read_file(&req);
    if (ret != 0) {
        puts("grep: cannot open file\n", ERROR_COLOR);
        return;
    }

    // pastikan null-terminated
    if (req.buffer_size > 0)
        buf[req.buffer_size - 1] = '\0';

    char *p = buf;
    char *line_start = p;

    while (*p) {
        if (*p == '\n' || *p == '\r') {
            char saved = *p;
            *p = '\0';

            if (str_contains(line_start, pat)) {
                puts(line_start, DEFAULT_COLOR);
                puts("\n", DEFAULT_COLOR);
            }

            *p = saved;
            line_start = p + 1;
        }
        p++;
    }

    // proses line terakhir kalau tidak diakhiri newline
    if (line_start < p) {
        if (str_contains(line_start, pat)) {
            puts(line_start, DEFAULT_COLOR);
            puts("\n", DEFAULT_COLOR);
        }
    }
}


// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
// COMMAND DISPATCH
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
void eval_command() {
    if (argc == 0) return;

    if (!strcmp(argv[0], "ls")) cmd_ls();
    else if (!strcmp(argv[0], "cat") && argc >= 2) cmd_cat(argv[1]);
    else if (!strcmp(argv[0], "cd") && argc >= 2) cmd_cd(argv[1]);
    else if (!strcmp(argv[0], "mkdir") && argc >= 2) cmd_mkdir(argv[1]);
    else if (!strcmp(argv[0], "rm") && argc >= 2) cmd_rm(argv[1]);
    else if (!strcmp(argv[0], "cp") && argc == 3) cmd_cp(argv[1], argv[2]);
    else if (!strcmp(argv[0], "mv") && argc == 3) cmd_mv(argv[1], argv[2]);
    else if (!strcmp(argv[0], "find") && argc == 2) cmd_find(argv[1]);
    else if (!strcmp(argv[0], "grep") && argc == 3) cmd_grep(argv[1], argv[2]);
    else {
        puts("Unknown command: ", ERROR_COLOR);
        puts(argv[0], ERROR_COLOR);
        puts("\n", ERROR_COLOR);
    }
}

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
// MAIN LOOP
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
int main(void) {
    activate_keyboard();

    puts("Selamat datang di tapOS!\n", 0x0E);

    while (1) {
        puts("user@tapOS:~$ ", PROMPT_COLOR);
        read_command();
        parse_command();
        eval_command();
    }

    return 0;
}