# tapOS - IF2130 Sistem Operasi 2025/2026

![Credit: 朧月](mascot.jpg)

**tapOS** adalah sebuah sistem operasi sederhana berbasis arsitektur x86 (32-bit) yang dikembangkan sebagai Tugas Besar mata kuliah **IF2130 Sistem Operasi**. OS ini memiliki fitur multitasking, manajemen memori virtual, filesystem EXT2, dan antarmuka *command line* (Shell) yang interaktif.

## 👥 Nama Kelompok
**Kelompok: [Nama Kelompok Kalian]**

| NIM | Nama Anggota |
| :--- | :--- |
| 13524009 | Mikhael Benrael Tampubolon |
| 13524032 | Juan Oloando Simanungkalit |
| 13524036 | Edward David Rumahorbo |
| 13524056 | Reinhard Alfonzo Hutabarat |

## 📑 Daftar Isi
- [Nama Kelompok](#-nama-kelompok)
- [Daftar Isi](#-daftar-isi)
- [Deskripsi Singkat](#-deskripsi-singkat)
- [Fitur yang Dibuat](#-fitur-yang-dibuat)
  - [Kernel & System](#kernel--system)
  - [Filesystem](#filesystem)
  - [User Shell](#user-shell)
- [Cara Run](#-cara-run)
- [Maskot Kelompok](#-maskot-kelompok)

## 📖 Deskripsi Singkat
tapOS dirancang dari nol (scratch) dimulai dari *bootloader*, *kernel setup*, hingga *user space*. Sistem ini mendukung eksekusi program pengguna (*ELF executable*), operasi file dasar, dan manajemen proses sederhana. Nama "tapOS" diambil dari [Jelaskan filosofi nama jika ada, atau biarkan kosong].

## ✨ Fitur yang Dibuat

Berikut adalah daftar fitur yang telah diimplementasikan dalam tapOS:

### Kernel & System
* **GDT & IDT**: Global Descriptor Table dan Interrupt Descriptor Table untuk menangani proteksi memori dan interupsi hardware.
* **Interrupt Handling**: Penanganan interupsi keyboard, timer, dan syscall.
* **Paging**: Manajemen memori virtual untuk isolasi alamat memori kernel dan user.
* **Scheduler**: Penjadwalan proses (*Multitasking*) dengan algoritma Round Robin/Priority [Sesuaikan dengan implementasi scheduler.c].
* **System Calls**: Interface penghubung antara user program dan kernel (total 18+ syscalls).

### Filesystem
* **EXT2 Support**: Driver untuk membaca dan menulis filesystem EXT2.
* **CRUD Operations**: Kemampuan membuat folder, menulis file, membaca direktori, dan menghapus file.

### User Shell (CLI)
Shell interaktif dengan fitur *autopath* dan *error handling*.

| Command | Deskripsi |
| :--- | :--- |
| `ls` | Menampilkan isi direktori saat ini (mendukung warna tipe file). |
| `cd <dir>` | Berpindah direktori (mendukung path absolut dan relatif). |
| `mkdir <dir>` | Membuat direktori baru. |
| `cat <file>` | Menampilkan isi file teks. |
| `cp <src> <dst>` | Menyalin file atau folder (rekursif). |
| `mv <src> <dst>` | Memindahkan atau mengubah nama file/folder. |
| `rm <file>` | Menghapus file atau folder. |
| `find <name>` | Mencari file secara rekursif dari direktori saat ini. |
| `grep <pat> <file>` | Mencari pola teks tertentu di dalam file. |
| `ps` | Menampilkan daftar proses yang berjalan (PID, State, Name). |
| `kill <pid>` | Menghentikan paksa proses berdasarkan PID. |
| `exec <prog>` | Menjalankan program eksternal. |
| `clear` | Membersihkan layar terminal. |
| `clock` | Menampilkan jam sistem (program eksternal). |
| `shutdown` | Mematikan sistem operasi (QEMU). |

#### 🍎 Special Feature
* **Bad Apple**: Memainkan animasi ASCII "Bad Apple" langsung di terminal tapOS.
    > Command: `badapple`

## 🚀 Cara Run

Pastikan Anda memiliki *dependencies* berikut: `gcc`, `nasm`, `make`, `genext2fs`, dan `qemu-system-i386`.

1.  **Clean System**

    Jika ingin membersihkan build sebelumnya:
    ```bash
    make clean
    ```

2.  **Jalankan OS**

    Lakukan kompilasi seluruh source code dan pembuatan image OS, serta jalankan tapOS menggunakan emulator QEMU:
    ```bash
    make run
    ```

## 🎨 Maskot Kelompok

Berikut adalah maskot resmi kelompok kami yang melambangkan semangat tapOS kami:

![Mascot](mascot.jpg)
*Credit: 朧月*

---
*Dibuat untuk memenuhi Tugas Besar IF2130 Sistem Operasi 2025/2026 - Institut Teknologi Bandung.*