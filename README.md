# Mini Shell (`mysh`)

Implementasi sederhana Unix-like shell menggunakan bahasa C untuk proyek mata kuliah Sistem Operasi. Program ini mensimulasikan siklus kerja shell (*Read–Parse–Execute*) dengan memanfaatkan *system call* POSIX seperti `fork()`, `execvp()`, `waitpid()`, `pipe()`, `dup2()`, `open()`, dan `chdir()`.

## Fitur Utama

* **Eksekusi Perintah & Argumen (v1–v2):** Menjalankan perintah eksternal lengkap dengan argumen (misalnya `ls -l`, `pwd`, `cat main.c`) serta menampilkan pesan error standar via `perror()` jika perintah tidak ditemukan.
* **Perintah Bawaan / *Built-in* (v2 & v5):**
  * `cd <folder>` — Berpindah direktori kerja secara langsung di proses induk menggunakan `chdir()`.
  * `history` — Menampilkan hingga 50 perintah terakhir yang dijalankan dalam sesi aktif.
  * `exit` — Menghentikan shell dengan rapi (juga mendukung `Ctrl + D` / EOF).
* ***Output Redirection* `>` (v3):** Membelokkan keluaran standar (`STDOUT`) ke file tujuan menggunakan `open()` dan `dup2()`.
* ***Pipe* `|` (v4):** Menghubungkan keluaran satu perintah menjadi masukan (`STDIN`) perintah berikutnya menggunakan `pipe()` dan dua proses anak.
* **Proses *Background* `&` & Anti-Zombie (v5):** Menjalankan perintah di latar belakang tanpa memblokir *prompt*, disertai pembersihan proses anak yang selesai secara *non-blocking* menggunakan `waitpid(-1, NULL, WNOHANG)`.

## Prasyarat

* Lingkungan Linux atau Windows Subsystem for Linux (WSL)
* *Compiler* `gcc`

## Cara Kompilasi & Menjalankan

1. *Clone* *repository* ini dan masuk ke foldernya:
   ```bash
   git clone [https://github.com/Puffilionrawr/minishell.git](https://github.com/Puffilionrawr/minishell.git)
   cd minishell
   ```

2. Kompilasi kode sumber (`main.c`) menjadi file biner `main`:
   ```bash
   gcc -Wall -Wextra main.c -o main
   ```

3. Jalankan shell:
   ```bash
   ./main
   ```

## Contoh Penggunaan

```text
mysh> pwd
/home/user/minishell
mysh> ls -l
total 24
-rwxr-xr-x 1 user user 17240 Dec  5 13:00 main
-rw-r--r-- 1 user user  5120 Dec  5 12:55 main.c
mysh> ls -l > daftar.txt
mysh> cat daftar.txt | grep main
-rwxr-xr-x 1 user user 17240 Dec  5 13:00 main
-rw-r--r-- 1 user user  5120 Dec  5 12:55 main.c
mysh> sleep 5 &
[Background] PID: 12345
mysh> history
1  pwd
2  ls -l
3  ls -l > daftar.txt
4  cat daftar.txt | grep main
5  sleep 5 &
6  history
mysh> exit
Dadah..
```

## Arsitektur Kode (`main.c`)

Kode dipecah secara modular agar setiap fungsi memiliki satu tanggung jawab:

| Fungsi | Tanggung Jawab |
| :--- | :--- |
| `pecah_input()` | Memecah baris input menjadi token argumen menggunakan `strtok()`. |
| `tangani_builtin()` | Menjalankan perintah bawaan (`cd`, `exit`, `history`) di proses induk sebelum `fork()`. |
| `cari_pipe()` | Mendeteksi indeks simbol `|` dalam daftar argumen. |
| `jalankan_pipe()` | Mengatur `pipe()`, dua `fork()`, `dup2()`, penutupan ujung pipa, dan `waitpid()`. |
| `jalankan_perintah()` | Menjalankan perintah tunggal, termasuk deteksi `&` (*background*) dan `>` (*redirect*). |
| `bersihkan_zombie()` | Membersihkan proses anak *background* yang sudah selesai dengan `WNOHANG`. |
| `simpan_riwayat()` / `tampilkan_riwayat()` | Menyimpan dan menampilkan riwayat perintah pada *array* statis (bebas *memory leak*). |

## Batasan Desain

* Hanya mendukung satu tingkat *pipe* (dua perintah, misalnya `cmd1 | cmd2`); *multi-pipe* berantai belum didukung.
* Operator `|`, `>`, dan `&` tidak dapat digabungkan dalam satu baris perintah yang sama.
* Belum mendukung *input redirection* (`<`), *append* (`>>`), serta pemrosesan tanda kutip (`"..."`).
* Riwayat perintah (`history`) bersifat sementara di memori (maksimal 50 baris) dan hilang saat shell ditutup.

## Penulis

* **Nama:** [Annabel A. D. C. Moore]
* **NIM:** [2607411046]

* **Nama:** [Galih Swara]
* **NIM:** [2607411083]

* **Nama:** [Muhammad Bincar Aulia Lubis]
* **NIM:** [2607411074]

* **Nama:** [ANeilo Febrian Utomo]
* **NIM:** [2607411047]

* **Nama:** [Praditya Putra]
* **NIM:** [2607411042]