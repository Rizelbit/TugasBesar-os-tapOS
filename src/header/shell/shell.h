#ifndef _SHELL_H
#define _SHELL_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "header/filesystem/ext2.h"
#include "header/stdlib/string.h"

#define MAX_COMMAND_LEN 128
#define MAX_PATH_LEN    256
#define MAX_ARGS        16
#define MAX_BUFFER      (BLOCK_SIZE * 2) // Buffer 1KB untuk 'cat'

// Warna Framebuffer
#define FG_BLACK      0x0
#define FG_BLUE       0x1
#define FG_GREEN      0x2
#define FG_CYAN       0x3
#define FG_RED        0x4
#define FG_MAGENTA    0x5
#define FG_BROWN      0x6
#define FG_LIGHT_GREY 0x7
#define FG_DARK_GREY  0x8
#define FG_LIGHT_BLUE 0x9
#define FG_LIGHT_GREEN 0xA
#define FG_LIGHT_CYAN  0xB
#define FG_LIGHT_RED   0xC
#define FG_LIGHT_MAGENTA 0xD
#define FG_YELLOW     0xE
#define FG_WHITE      0xF


/* --- Syscall Wrappers (User-space) --- */

/**
 * @brief Wrapper C untuk instruksi 'int 0x30'.
 */
void syscall(uint32_t eax, uint32_t ebx, uint32_t ecx, uint32_t edx);

/**
 * @brief Meminta kernel untuk mengaktifkan penerimaan input keyboard.
 */
void shell_activate_keyboard(void);

/**
 * @brief Meminta kernel untuk satu karakter dari buffer keyboard.
 * @return Karakter ASCII, atau 0 jika buffer kosong.
 */
char shell_getchar(void);

/**
 * @brief Meminta kernel untuk mencetak satu karakter.
 */
void shell_putchar(char c, uint8_t color);

/**
 * @brief Meminta kernel untuk mencetak string.
 */
void shell_puts(const char *str, uint8_t color);

/**
 * @brief Meminta kernel untuk clear screen (syscall 8).
 */
void shell_clear(void);

/**
 * @brief Meminta kernel untuk membaca file (syscall 0).
 * @return Kode error dari kernel.
 */
int8_t shell_read(struct EXT2DriverRequest *req);

/**
 * @brief Meminta kernel untuk membaca direktori (syscall 1).
 * @return Kode error dari kernel.
 */
int8_t shell_read_dir(struct EXT2DriverRequest *req);

/**
 * @brief Meminta kernel untuk menulis file/dir (syscall 2).
 * @return Kode error dari kernel.
 */
int8_t shell_write(struct EXT2DriverRequest *req);

/**
 * @brief Meminta kernel untuk menghapus file/dir (syscall 3).
 * @return Kode error dari kernel.
 */
int8_t shell_delete(struct EXT2DriverRequest *req);


/* --- Implementasi Perintah Shell --- */

/**
 * @brief Perintah 'ls' - Menampilkan isi direktori.
 * @param cwd_inode Inode dari direktori saat ini.
 * @param args Argumen (opsional).
 */
void shell_cmd_ls(uint32_t cwd_inode, const char* args);

/**
 * @brief Perintah 'cat' - Menampilkan isi file.
 * @param cwd_inode Inode dari direktori saat ini.
 * @param filename Nama file yang akan dibaca.
 */
void shell_cmd_cat(uint32_t cwd_inode, const char* filename);

/**
 * @brief Perintah 'mkdir' - Membuat direktori baru.
 * @param cwd_inode Inode dari direktori saat ini.
 * @param dirname Nama direktori baru.
 */
void shell_cmd_mkdir(uint32_t cwd_inode, const char* dirname);

/**
 * @brief Perintah 'cd' - Mengubah direktori kerja.
 * @param cwd_inode_ptr Pointer ke inode direktori saat ini (akan diubah).
 * @param path Path tujuan (mis: "folder1" atau "..").
 */
void shell_cmd_cd(uint32_t *cwd_inode_ptr, const char* path);

// (Implementasi 'cp', 'mv', 'rm' tidak dispesifikasikan di PDF 3.3.2.2)
// Sesuai PDF 3.3.2.2, hanya cd, ls, mkdir, cat.

/**
 * @brief Memproses dan mengeksekusi buffer perintah.
 * @param cwd_inode_ptr Pointer ke inode direktori saat ini (akan diubah oleh 'cd').
 * @param cmd_buffer Buffer berisi perintah.
 */
void shell_exec_command(uint32_t *cwd_inode_ptr, const char* cmd_buffer);

#endif