# Mini Shell (`mysh`)

Implementasi sederhana Unix-like shell menggunakan bahasa C untuk proyek akhir mata kuliah Sistem Operasi. Program ini mensimulasikan siklus kerja shell (*Read-Parse-Execute*) dengan memanfaatkan *system call* POSIX secara langsung, meliputi `fork()`, `execvp()`, `waitpid()`, `chdir()`, `open()`, `dup2()`, `pipe()`, `close()`, dan `signal()`.

## Fitur Utama

* **Eksekusi Perintah & Argumen (v1-v2):** Menjalankan perintah eksternal lengkap dengan argumen (misalnya `ls -l`, `pwd`, `echo`, `cat main.c`) serta menampilkan pesan galat standar via `perror("mysh")` jika perintah tidak ditemukan.
* **Perintah Bawaan / *Built-in* (v2 & v5):**
  * `cd <folder>`: Berpindah direktori kerja secara langsung di proses induk menggunakan `chdir()`.
  * `history`: Menampilkan hingga 50 perintah terakhir yang dijalankan dalam sesi aktif (larik statis FIFO tanpa `malloc()`).
  * `exit`: Menghentikan shell dengan rapi (mencetak `Dadah..`, juga mendukung `Ctrl + D` / EOF).
* ***Output Redirection* `>` (v3):** Membelokkan keluaran standar (`STDOUT`) ke berkas tujuan menggunakan `open()` (`O_WRONLY | O_CREAT | O_TRUNC`, mode `0644`) dan `dup2()`.
* ***Pipe* Tunggal `|` (v4):** Menghubungkan keluaran satu perintah menjadi masukan (`STDIN`) perintah berikutnya menggunakan `pipe()` dan dua proses anak, disertai penutupan seluruh ujung pipa yang tidak terpakai agar terhindar dari *deadlock*.
* **Proses *Background* `&` & Anti-Zombie (v5):** Menjalankan perintah di latar belakang tanpa memblokir *prompt*, disertai pembersihan proses anak yang telah selesai secara *non-blocking* menggunakan `waitpid(-1, NULL, WNOHANG)` sebelum *prompt* tampil dan segera setelah masukan terbaca.
* **Ketahanan Sinyal, CRLF, & Validasi Operator:** Proses induk mengabaikan `SIGINT` (`Ctrl + C`) dan memulihkannya hanya pada anak *foreground* agar `mysh` tidak ikut mati, membersihkan karakter `\r\n` dari masukan berformat Windows, serta menolak sintaks ilegal secara eksplisit (`> >`, *multi-pipe*, dan penggunaan operator pada perintah bawaan).

## Prasyarat

* Lingkungan Linux atau Windows Subsystem for Linux (WSL)
* *Compiler* `gcc`

## Cara Kompilasi & Menjalankan

1. *Clone* *repository* ini dan masuk ke foldernya:
   ```bash
   git clone https://github.com/Puffilionrawr/minishell.git
   cd minishell
   ```

2. Kompilasi kode sumber (`main.c`) menjadi berkas biner `main`:
   ```bash
   gcc -Wall -Wextra -pedantic -o main main.c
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
total 36
-rwxr-xr-x 1 user user 21472 Dec 13 12:30 main
-rw-r--r-- 1 user user  9127 Dec 13 11:00 main.c
mysh> ls -l > daftar.txt
mysh> cat daftar.txt | grep main
-rwxr-xr-x 1 user user 21472 Dec 13 12:30 main
-rw-r--r-- 1 user user  9127 Dec 13 11:00 main.c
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

Kode (335 baris) dipecah secara modular ke dalam 11 fungsi agar setiap bagian memiliki tanggung jawab tunggal:

| Fungsi | Tanggung Jawab |
| :--- | :--- |
| `adalah_operator()` | Memeriksa apakah sebuah token adalah operator `>`, `|`, atau `&` untuk validasi sintaks. |
| `adalah_builtin()` | Memeriksa apakah perintah pertama merupakan perintah bawaan (`exit`, `cd`, atau `history`). |
| `simpan_riwayat()` / `tampilkan_riwayat()` | Menyimpan dan menampilkan riwayat perintah pada larik statis `riwayat[50][1024]` dengan geser FIFO (bebas *memory leak*). |
| `bersihkan_zombie()` | Membersihkan proses anak *background* yang sudah selesai menggunakan loop `waitpid(-1, NULL, WNOHANG)`. |
| `pecah_input()` | Memecah baris masukan menjadi larik token argumen `args[]` berbasis spasi/tab dengan `strtok()`. |
| `tangani_builtin()` | Menolak operator pada perintah bawaan, lalu menjalankan `exit`, `cd`, atau `history` di proses induk sebelum `fork()`. |
| `cari_pipe()` | Mendeteksi indeks kemunculan pertama simbol `|` dalam daftar argumen. |
| `jalankan_pipe()` | Memvalidasi *pipe* tunggal, mengatur `pipe()`, dua `fork()`, pemulihan `SIGINT`, `dup2()`, penutupan seluruh ujung pipa, dan `waitpid()`. |
| `jalankan_perintah()` | Menjalankan perintah tunggal, termasuk deteksi `&` (*background*), validasi & eksekusi `>` (*redirect*), pemulihan `SIGINT` pada *foreground*, dan `waitpid()`. |
| `main()` | Mengatur `signal(SIGINT, SIG_IGN)`, menjalankan loop *Read-Parse-Execute*, memanggil `bersihkan_zombie()` sebelum dan sesudah `fgets()`, serta meneruskan perintah ke *dispatcher*. |

## Batasan Desain

* Hanya mendukung satu tingkat *pipe* (dua perintah, misalnya `cmd1 | cmd2`); *multi-pipe* berantai ditolak secara eksplisit.
* Operator *pipe* (`|`) tidak dapat digabungkan dengan `>` atau `&`, dan perintah bawaan (`cd`, `history`, `exit`) tidak mendukung operator `|`, `>`, maupun `&`. Kombinasi `>` dan `&` pada perintah eksternal tunggal tetap didukung (misalnya `ls > hasil.txt &`).
* Operator `>`, `|`, dan `&` wajib dipisahkan oleh spasi atau tab dari argumen di sekitarnya. Belum mendukung *input redirection* (`<`), *append* (`>>`), ekspansi direktori beranda (`~`), maupun argumen bertanda kutip (`"..."`).
* Panjang baris masukan dibatasi maksimal 1.024 byte (`MAX_INPUT`), jumlah argumen maksimal 63 token (`MAX_ARGS - 1`), dan riwayat perintah (`history`) bersifat sementara di memori (maksimal 50 baris) sehingga hilang saat shell ditutup.

## Penulis (Kelompok 5 - TI 1C PNJ)

* **Ketua:** Galih Swara (2607411083)
* **Anggota 1:** Annabel Alena D. C. Moore (2607411046)
* **Anggota 2:** Muhammad Bincar Aulia Lubis (2607411074)
* **Anggota 3:** Neilo Febrian Utomo (2607411047)
* **Anggota 4:** Praditya Putra (2607411042)
