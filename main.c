#include <stdio.h>
#include <string.h>
#include <stdlib.h>    // exit()
#include <unistd.h>    // fork(), execvp(), pipe(), dup2(), close(), chdir()
#include <sys/wait.h>  // waitpid(), WNOHANG
#include <fcntl.h>     // open(), O_WRONLY, O_CREAT, O_TRUNC
#include <signal.h>    // signal(), SIGINT, SIG_IGN, SIG_DFL

#define MAX_INPUT 1024
#define MAX_ARGS 64
#define MAX_HISTORY 50

// Penyimpanan riwayat perintah di memori (statis agar bebas memory leak)
char riwayat[MAX_HISTORY][MAX_INPUT];
int jumlah_riwayat = 0;

// Helper: cek apakah token merupakan operator shell
int adalah_operator(const char *token) {
    return strcmp(token, ">") == 0 ||
           strcmp(token, "|") == 0 ||
           strcmp(token, "&") == 0;
}

// Helper: cek apakah perintah termasuk perintah bawaan (built-in)
int adalah_builtin(const char *cmd) {
    return strcmp(cmd, "exit") == 0 ||
           strcmp(cmd, "cd") == 0 ||
           strcmp(cmd, "history") == 0;
}

// 1. Menyimpan perintah ke daftar riwayat
void simpan_riwayat(const char *perintah) {
    if (jumlah_riwayat < MAX_HISTORY) {
        snprintf(riwayat[jumlah_riwayat], MAX_INPUT, "%s", perintah);
        jumlah_riwayat++;
    } else {
        // Jika penuh, geser semua riwayat ke atas dan buang yang paling lama
        for (int i = 1; i < MAX_HISTORY; i++) {
            strcpy(riwayat[i - 1], riwayat[i]);
        }
        snprintf(riwayat[MAX_HISTORY - 1], MAX_INPUT, "%s", perintah);
    }
}

// 2. Menampilkan seluruh riwayat perintah
void tampilkan_riwayat(void) {
    for (int i = 0; i < jumlah_riwayat; i++) {
        printf("%d  %s\n", i + 1, riwayat[i]);
    }
}

// 3. Membersihkan proses anak background yang sudah selesai (anti-zombie)
void bersihkan_zombie(void) {
    while (waitpid(-1, NULL, WNOHANG) > 0) {
        // Loop terus berjalan selama masih ada proses anak yang selesai
    }
}

// 4. Memecah satu baris teks menjadi array kata (token)
void pecah_input(char *baris, char **args) {
    int i = 0;
    char *token = strtok(baris, " \t");
    while (token != NULL && i < MAX_ARGS - 1) {
        args[i] = token;
        i++;
        token = strtok(NULL, " \t");
    }
    args[i] = NULL;
}

// 5. Menangani perintah bawaan (exit, cd, history)
// Nilai balik: -1 keluar shell, 1 perintah bawaan selesai, 0 bukan bawaan
int tangani_builtin(char **args) {
    if (!adalah_builtin(args[0])) {
        return 0;
    }

    // Tolak penggunaan operator '|', '>', atau '&' pada perintah bawaan
    for (int i = 1; args[i] != NULL; i++) {
        if (adalah_operator(args[i])) {
            printf("mysh: perintah bawaan '%s' tidak mendukung operator |, >, atau &\n", args[0]);
            return 1;
        }
    }

    if (strcmp(args[0], "exit") == 0) {
        printf("Dadah..\n");
        return -1;
    }

    if (strcmp(args[0], "cd") == 0) {
        if (args[1] == NULL) {
            printf("mysh: butuh argumen folder\n");
        } else if (chdir(args[1]) != 0) {
            perror("cd");
        }
        return 1;
    }

    if (strcmp(args[0], "history") == 0) {
        tampilkan_riwayat();
        return 1;
    }

    return 0;
}

// 6. Mencari posisi simbol '|' di dalam daftar argumen
int cari_pipe(char **args) {
    for (int j = 0; args[j] != NULL; j++) {
        if (strcmp(args[j], "|") == 0) {
            return j;
        }
    }
    return -1;
}

// 7. Menjalankan dua perintah yang dihubungkan dengan pipe '|'
void jalankan_pipe(char **args, int pipe_idx) {
    if (pipe_idx == 0 || args[pipe_idx + 1] == NULL) {
        printf("mysh: format pipe salah (contoh: ls | grep txt)\n");
        return;
    }

    // Validasi: tolak multi-pipe atau kombinasi '|' dengan '>' / '&'
    for (int j = 0; args[j] != NULL; j++) {
        if (j == pipe_idx) {
            continue;
        }
        if (strcmp(args[j], "|") == 0) {
            printf("mysh: hanya mendukung satu tingkat pipe (contoh: ls | grep txt)\n");
            return;
        }
        if (strcmp(args[j], ">") == 0 || strcmp(args[j], "&") == 0) {
            printf("mysh: operator pipe '|' tidak dapat digabung dengan '>' atau '&'\n");
            return;
        }
    }

    args[pipe_idx] = NULL;

    char *args2[MAX_ARGS];
    int k = 0;
    for (int m = pipe_idx + 1; args[m] != NULL && k < MAX_ARGS - 1; m++) {
        args2[k] = args[m];
        k++;
    }
    args2[k] = NULL;

    int fd[2];
    if (pipe(fd) < 0) {
        perror("pipe");
        return;
    }

    pid_t pid1 = fork();
    if (pid1 < 0) {
        perror("fork");
        close(fd[0]);
        close(fd[1]);
        return;
    } else if (pid1 == 0) {
        signal(SIGINT, SIG_DFL);
        dup2(fd[1], STDOUT_FILENO);
        close(fd[0]);
        close(fd[1]);
        execvp(args[0], args);
        perror("mysh");
        exit(1);
    }

    pid_t pid2 = fork();
    if (pid2 < 0) {
        perror("fork");
        close(fd[0]);
        close(fd[1]);
        waitpid(pid1, NULL, 0);
        return;
    } else if (pid2 == 0) {
        signal(SIGINT, SIG_DFL);
        dup2(fd[0], STDIN_FILENO);
        close(fd[0]);
        close(fd[1]);
        execvp(args2[0], args2);
        perror("mysh");
        exit(1);
    }

    close(fd[0]);
    close(fd[1]);
    int status1 = 0, status2 = 0;
    waitpid(pid1, &status1, 0);
    waitpid(pid2, &status2, 0);
    if (WIFSIGNALED(status1) || WIFSIGNALED(status2)) {
        printf("\n");
    }
}

// 8. Menjalankan perintah tunggal (mendukung redirect '>' dan background '&')
void jalankan_perintah(char **args) {
    // Cek apakah token terakhir adalah '&' (background)
    int is_background = 0;
    int last_idx = 0;
    while (args[last_idx] != NULL) {
        last_idx++;
    }
    if (last_idx > 0 && strcmp(args[last_idx - 1], "&") == 0) {
        is_background = 1;
        args[last_idx - 1] = NULL; // Hapus '&' dari daftar argumen
    }

    if (args[0] == NULL) {
        printf("mysh: tidak ada perintah sebelum &\n");
        return;
    }

    // Cek tanda redirect output '>'
    char *file_output = NULL;
    int syntax_error = 0;

    for (int j = 0; args[j] != NULL; j++) {
        if (strcmp(args[j], ">") == 0) {
            if (args[j + 1] == NULL) {
                printf("mysh: butuh nama file setelah >\n");
                syntax_error = 1;
            } else if (adalah_operator(args[j + 1])) {
                printf("mysh: nama file tidak valid setelah >\n");
                syntax_error = 1;
            } else if (args[j + 2] != NULL) {
                printf("mysh: format redirect salah (contoh: ls > hasil.txt)\n");
                syntax_error = 1;
            } else {
                file_output = args[j + 1];
                args[j] = NULL;
            }
            break;
        }
    }

    if (syntax_error || args[0] == NULL) {
        if (!syntax_error) {
            printf("mysh: tidak ada perintah sebelum >\n");
        }
        return;
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
    } else if (pid == 0) {
        // Proses foreground tetap merespons Ctrl+C; background mengabaikan SIGINT
        if (!is_background) {
            signal(SIGINT, SIG_DFL);
        }

        if (file_output != NULL) {
            int fd = open(file_output, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd < 0) {
                perror("open");
                exit(1);
            }
            dup2(fd, STDOUT_FILENO);
            close(fd);
        }

        execvp(args[0], args);
        perror("mysh");
        exit(1);
    } else {
        if (is_background) {
            printf("[Background] PID: %d\n", pid);
        } else {
            int status;
            waitpid(pid, &status, 0);
            if (WIFSIGNALED(status)) {
                printf("\n");
            }
        }
    }
}

int main(void) {
    char baris[MAX_INPUT];
    char baris_asli[MAX_INPUT];
    char *args[MAX_ARGS];

    // Proses induk shell mengabaikan SIGINT agar Ctrl+C tidak mematikan mysh
    signal(SIGINT, SIG_IGN);

    while (1) {
        // Bersihkan proses background yang sudah selesai sebelum menampilkan prompt
        bersihkan_zombie();

        printf("mysh> ");
        fflush(stdout);

        if (fgets(baris, sizeof(baris), stdin) == NULL) {
            printf("\nDadah..\n");
            break;
        }

        // Bersihkan juga proses background yang selesai saat shell menunggu input
        bersihkan_zombie();

        baris[strcspn(baris, "\r\n")] = '\0';

        // Salin teks utuh SEBELUM strtok() memotongnya dengan '\0'
        strcpy(baris_asli, baris);

        pecah_input(baris, args);

        if (args[0] == NULL) {
            continue;
        }

        // Simpan ke riwayat hanya jika input tidak kosong
        simpan_riwayat(baris_asli);

        int status_builtin = tangani_builtin(args);
        if (status_builtin == -1) {
            break;
        } else if (status_builtin == 1) {
            continue;
        }

        int pipe_idx = cari_pipe(args);
        if (pipe_idx != -1) {
            jalankan_pipe(args, pipe_idx);
        } else {
            jalankan_perintah(args);
        }
    }

    return 0;
}
