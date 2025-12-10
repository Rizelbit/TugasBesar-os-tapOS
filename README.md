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
- [Nama Kelompok](#nama-kelompok)
- [Daftar Isi](#daftar-isi)
- [Lore](#lore)
- [Deskripsi Singkat](#deskripsi-singkat)
- [Fitur yang Dibuat](#fitur-yang-dibuat)
  - [Kernel & System](#kernel--system)
  - [Filesystem](#filesystem)
  - [User Shell](#user-shell)
- [Cara Build & Run](#cara-build--run)
- [Maskot Kelompok](#maskot-kelompok)

## 🔮 Lore
"Satu-satunya cara mengubah masa depan adalah dengan menimpa Memory Address masa lalu."

Semuanya bermula dari rumor perpustakaan itu. Jam 25:00. Lift Labtek V. Tombol lantai 5 yang seharusnya tidak ada.

Ketika **Mikhael**, **Juan**, **Edward**, dan **Reinhard** menekan tombol itu, mereka tidak dibawa ke ruang sekretariat rahasia. Lift itu bergetar hebat, meluncur jatuh menembus batas realitas, bukan ke bawah, tapi *ke dalam*. Ke dalam *Kernel Space*.

Mereka mendarat di **Ganesha District 0x00**, sebuah *wasteland* digital yang hancur lebur. Langitnya berwarna *#0000FF* (Blue Screen of Death). Di sini, waktu tidak berjalan linear, melainkan berputar dalam *infinite loop* penderitaan. Ribuan *Process* tanpa tuan (Zombie Processes) berkeliaran, memangsa *resources* tanpa ampun. Sebuah rezim tiran bernama **"The Bloatware"** menguasai *Global Descriptor Table*, menindas *User Space* dengan alokasi memori yang tidak adil.

Di tengah kekacauan itu, Mikhael berdiri. Jubah hitamnya (yang entah kenapa sekarang memiliki bordiran `root@tapOS`) berkibar di tengah badai *Interrupt*.

"Oi," ucap Mikhael pelan, tapi suaranya bergema ke seluruh *Bus System*. "Kita tidak datang ke sini untuk menjadi *user*."

Juan, dengan tatapan dingin, membetulkan kacamatanya sembari menggenggam *File Descriptor* yang bersinar seperti katana. "Sistem file ini busuk sampai ke *inode*-nya. Kita harus memformat ulang... semuanya."

Edward melangkah maju, tubuhnya dikelilingi aura *Paging* yang tak tertembus. Ia adalah benteng pertahanan terakhir melawan *Segmentation Fault*. "Biar aku yang menahan beban memorinya. Kalian majulah."

Dan Reinhard, sang *Driver Master*, menyeringai lebar sambil menghubungkan jiwanya langsung ke *Port I/O*. "Mesin ini... dia menangis, Mikhael. Dia memohon untuk dibebaskan."

Mereka bukan lagi mahasiswa biasa. Mereka adalah **Toman (TapOS Maniacs)**.

Mereka menyadari kebenaran yang mengerikan: Mereka terjebak dalam *Time Leap*. Setiap kali kode mereka *crash*, setiap kali *Kernel Panic* terjadi, mereka terlempar kembali ke masa lalu—ke baris pertama `main()`. Mereka telah mati ribuan kali. Mereka telah melihat *stack overflow* menenggelamkan dunia ini berulang kali.

Tapi kali ini berbeda.

"Dengar!" teriak Mikhael, menunjuk ke arah *CPU Core* yang menjulang tinggi seperti menara Babel. "Kita akan merebut tahta *Ring 0*. Kita akan menulis ulang takdir dunia ini, *byte* demi *byte*! Kita tidak akan berhenti sampai bendera **tapOS** berkibar di atas Hardware ini! Jika dunia ini menolak kita dengan Exception, KITA AKAN MENANGANI INTERRUPT-NYA SENDIRI!"

Malam itu, di bawah sorotan lampu neon biner, **The Four Kernel Kings** bersumpah. Bukan untuk lulus kuliah. Bukan untuk nilai A. Tapi untuk sebuah revolusi sistem operasi yang begitu indah, begitu cepat, dan begitu *bombastis*, hingga Tuhan sendiri mungkin akan melakukan sudo reboot untuk melihatnya.

Pertarungan menduduki *Memory Address 0x00100000* baru saja dimulai.

**Ini bukan sekadar OS. Ini adalah balas dendam kami terhadap dunia yang buggy.**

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

### User Shell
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

## 🚀 Cara Build & Run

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