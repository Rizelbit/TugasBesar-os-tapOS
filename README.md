# 🎌 tapOS - Tahan Posisi Operating System 🎌

![Credit: 朧月](tapOS.png)

<div align="center">

![Arch](https://img.shields.io/badge/Architecture-x86_32bit-darkblue?style=for-the-badge&logo=intel)
![Language](https://img.shields.io/badge/Language-C_%26_Assembly-blue?style=for-the-badge&logo=c)
![Status](https://img.shields.io/badge/Status-INVINCIBLE-red?style=for-the-badge)
![Gang](https://img.shields.io/badge/Team-TOMAN-magenta?style=for-the-badge)

**"Kekuatan sejati bukanlah tentang tidak pernah crash, tapi tentang seberapa kuat kau menahan state saat dunia runtuh di sekitarmu."**

</div>

---

## 👊 The Toman Founders (Kelompok)

**Kelompok: tapOS**

> *"Kita tidak bertarung sendirian. Kita membangun kernel ini bersama-sama!"*

| 🆔 NIM | 👤 Nama Anggota (Divisi 9) |
| :--- | :--- |
| **13524009** | Mikhael Benrael Tampubolon |
| **13524032** | Juan Oloando Simanungkalit |
| **13524036** | Edward David Rumahorbo |
| **13524056** | Reinhard Alfonzo Hutabarat |

---

## 📑 Daftar Isi
- [Deskripsi Singkat](#-deskripsi-singkat)
- [Lore & Misi](#lore)
- [Fitur Utama](#-fitur-yang-dibuat)
  - [Kernel & System](#-kernel--system)
  - [Filesystem](#-filesystem)
  - [User Shell](#-user-shell)
- [Cara Build & Run](#-cara-build--run)

---

## 🔥 Deskripsi Singkat

**tapOS** adalah sebuah sistem operasi sederhana namun tangguh berbasis arsitektur **x86 (32-bit)** yang dikembangkan sebagai Tugas Besar mata kuliah **IF2130 Sistem Operasi**. tapOS dirancang dari nol (scratch) dimulai dari *bootloader*, *kernel setup*, hingga *user space*. Nama "tapOS" diambil dari frasa "Tahan Posisi" yang menandakan Sistem Operasi ini merupakan benteng pertahanan terakhir untuk merebut tahta Ring 0 dan menjaga integritas memori dari kehancuran total..

Layaknya *Mikey* yang tak terkalahkan, OS ini memiliki **kernel** yang solid. Dilengkapi dengan fitur multitasking, manajemen memori virtual yang cerdas, filesystem EXT2 yang rapi (seperti *Draken* yang mengurus segalanya), dan antarmuka *command line* (Shell) yang interaktif dan responsif.

---

## 🔮 Lore
"Satu-satunya cara mengubah masa depan adalah dengan menimpa Memory Address masa lalu."

Semuanya bermula dari rumor perpustakaan itu. Jam 25:00. Lift Labtek V. Tombol lantai 5 yang seharusnya tidak ada.

Ketika **Mikhael**, **Juan**, **Edward**, dan **Alfonzo** menekan tombol itu, mereka tidak dibawa ke ruang sekretariat rahasia. Lift itu bergetar hebat, meluncur jatuh menembus batas realitas, bukan ke bawah, tapi *ke dalam*. Ke dalam *Kernel Space*.

Mereka mendarat di **Ganesha District 0x00**, sebuah *wasteland* digital yang hancur lebur. Langitnya berwarna *#0000FF* (Blue Screen of Death). Di sini, waktu tidak berjalan linear, melainkan berputar dalam *infinite loop* penderitaan. Ribuan *Process* tanpa tuan (Zombie Processes) berkeliaran, memangsa *resources* tanpa ampun. Sebuah rezim tiran bernama **"The Bloatware"** menguasai *Global Descriptor Table*, menindas *User Space* dengan alokasi memori yang tidak adil.

Di tengah kekacauan itu, Mikhael berdiri. Jubah hitamnya (yang entah kenapa sekarang memiliki bordiran `root@tapOS`) berkibar di tengah badai *Interrupt*.

"Oi," ucap Mikhael pelan, tapi suaranya bergema ke seluruh *Bus System*. "Kita tidak datang ke sini untuk menjadi *user*."

Juan, dengan tatapan dingin, membetulkan kacamatanya sembari menggenggam *File Descriptor* yang bersinar seperti katana. "Sistem file ini busuk sampai ke *inode*-nya. Kita harus memformat ulang... semuanya."

Edward melangkah maju, tubuhnya dikelilingi aura *Paging* yang tak tertembus. Ia adalah benteng pertahanan terakhir melawan *Segmentation Fault*. "Biar aku yang menahan beban memorinya. Kalian majulah."

Dan Alfonzo, sang *Driver Master*, menyeringai lebar sambil menghubungkan jiwanya langsung ke *Port I/O*. "Mesin ini... dia menangis, Mikhael. Dia memohon untuk dibebaskan."

Mereka bukan lagi mahasiswa biasa. Mereka adalah **Toman (TapOS Maniacs)**.

Mereka menyadari kebenaran yang mengerikan: Mereka terjebak dalam *Time Leap*. Setiap kali kode mereka *crash*, setiap kali *Kernel Panic* terjadi, mereka terlempar kembali ke masa lalu, ke baris pertama `main()`. Mereka telah mati ribuan kali. Mereka telah melihat *stack overflow* menenggelamkan dunia ini berulang kali.

Tapi kali ini berbeda.

"Dengar!" teriak Mikhael, menunjuk ke arah *CPU Core* yang menjulang tinggi seperti menara Babel. "Kita akan merebut tahta *Ring 0*. Kita akan menulis ulang takdir dunia ini, *byte* demi *byte*! Kita tidak akan berhenti sampai bendera **tapOS** berkibar di atas Hardware ini! Jika dunia ini menolak kita dengan Exception, KITA AKAN MENANGANI INTERRUPT-NYA SENDIRI!"

Malam itu, di bawah sorotan lampu neon biner, **The Four Kernel Kings** bersumpah. Bukan untuk lulus kuliah. Bukan untuk nilai A. Tapi untuk sebuah revolusi sistem operasi yang begitu indah, begitu cepat, dan begitu *bombastis*, hingga Tuhan sendiri mungkin akan melakukan sudo reboot untuk melihatnya.

Pertarungan menduduki *Memory Address 0x00100000* baru saja dimulai.

**Ini bukan sekadar OS. Ini adalah balas dendam kami terhadap dunia yang buggy.**

## ✨ Fitur yang Dibuat

Berikut adalah daftar fitur yang telah diimplementasikan dalam tapOS:

### 🧠 Kernel & System (The Leader)
> *Otak dari segalanya. Fondasi yang tak tergoyahkan.*
* **GDT & IDT**: Global Descriptor Table dan Interrupt Descriptor Table untuk menangani proteksi memori dan interupsi hardware.
* **Interrupt Handling**: Penanganan interupsi keyboard, timer, dan syscall.
* **Paging**: Manajemen memori virtual untuk isolasi alamat memori kernel dan user.
* **Scheduler**: Penjadwalan proses (*Multitasking*) dengan algoritma Round Robin.
* **System Calls**: Interface penghubung antara user program dan kernel.

### 🗄️ Filesystem (The Vice-Leader)
> *Menjaga data tetap terorganisir dan aman.*
* **EXT2 Support**: Driver untuk membaca dan menulis filesystem EXT2.
* **CRUD Operations**: Kemampuan membuat folder, menulis file, membaca direktori, dan menghapus file.

### 💻 User Shell (The Partner)
> *Wajah dari tapOS. Tempat user berinteraksi.*
* **Command Line Interface**: Shell interaktif dengan *history* dan *autocomplete* sederhana.
* **Built-in Commands**: Utilitas dasar seperti `ls`, `cd`, `cat`, dll.
* **External Program Execution**: Mampu menjalankan program biner terpisah (ELF/Binary) dari disk.

## 🎮 Command List

Berikut adalah senjata (command) yang bisa kamu gunakan di terminal **tapOS**:

### 📂 File Operations
| Command | 📝 Deskripsi |
| :--- | :--- |
| `ls` | Menampilkan daftar file dan folder di direktori saat ini. |
| `cd <dir>` | Berpindah direktori (Gunakan `..` untuk kembali). |
| `mkdir <dir>` | Membuat markas (folder) baru. |
| `cat <file>` | Membaca isi surat/file teks. |
| `cp <src> <dst>` | Menyalin file atau folder (rekursif). |
| `mv <src> <dst>` | Memindahkan atau mengubah nama file/folder. |
| `rm <file>` | Menghancurkan (menghapus) file atau folder. |
| `find <name>` | Mencari jejak file secara rekursif. |
| `grep <pat> <file>` | Mencari pola teks tertentu di dalam file. |

### ⚙️ System Operations
| Command | 📝 Deskripsi |
| :--- | :--- |
| `ps` | Menampilkan daftar anggota (proses) yang sedang aktif. |
| `kill <pid>` | Menghentikan paksa proses pembangkang berdasarkan PID. |
| `exec <prog>` | Menjalankan program eksternal dari disk. |
| `export` | Mengatur Environment Variable (PATH) agar command lebih fleksibel. |
| `clear` | Membersihkan layar terminal agar kembali bersih. |
| `clock` | Menampilkan waktu saat ini (CMOS). |
| `shutdown` | Mematikan sistem operasi (QEMU). |

### 🌟 Special Features (The Toman Spirit)
| Command | 📝 Deskripsi |
| :--- | :--- |
| `badapple` | 🍎 Memainkan animasi legendaris "Bad Apple" (ASCII Art). |
| `donut` | 🍩 Menampilkan animasi Donut 3D berputar menggunakan matematika *fixed-point*. |
| `music` | 🎵 Memutar lagu kebanggaan **"Imperial March"** menggunakan PC Speaker. |

---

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

---
*Dibuat untuk memenuhi Tugas Besar IF2130 Sistem Operasi 2025/2026 - Institut Teknologi Bandung.*