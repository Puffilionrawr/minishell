#include <stdio.h>
#include <string.h>
#include <stdlib.h>    // exit()
#include <unistd.h>    // fork(), execvp(), pipe(), dup2(), close(), chdir()
#include <sys/wait.h>  // waitpid()
#include <fcntl.h>     // open(), O_WRONLY, O_CREAT, O_TRUNC

#define MAX_INPUT 1024
#define MAX_ARGS 64

// 1. Memecah satu baris teks menjadi array kata (token)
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

// 2. Menangani perintah bawaan (exit dan cd)
// Nilai balik: -1 keluar shell, 1 perintah bawaan selesai, 0 bukan bawaan
int tangani_builtin(char **args) {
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

    return 0;
}

// 3. Mencari posisi simbol '|' di dalam daftar argumen
int cari_pipe(char **args) {
    for (int j = 0; args[j] != NULL; j++) {
        if (strcmp(args[j], "|") == 0) {
            return j;
        }
    }
    return -1;
}

// 4. Menjalankan dua perintah yang dihubungkan dengan pipe '|'
void jalankan_pipe(char **args, int pipe_idx) {
    if (pipe_idx == 0 || args[pipe_idx + 1] == NULL) {
        printf("mysh: format pipe salah (contoh: ls | grep txt)\n");
        return;
    }

    // Potong perintah kiri di posisi '|'
    args[pipe_idx] = NULL;

    // Salin perintah kanan ke array args2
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

    // Anak 1: jalankan perintah kiri (output -> pipa)
    pid_t pid1 = fork();
    if (pid1 < 0) {
        perror("fork");
        close(fd[0]);
        close(fd[1]);
        return;
    } else if (pid1 == 0) {
        dup2(fd[1], STDOUT_FILENO);
        close(fd[0]);
        close(fd[1]);
        execvp(args[0], args);
        perror("mysh");
        exit(1);
    }

    // Anak 2: jalankan perintah kanan (input <- pipa)
    pid_t pid2 = fork();
    if (pid2 < 0) {
        perror("fork");
        close(fd[0]);
        close(fd[1]);
        waitpid(pid1, NULL, 0);
        return;
    } else if (pid2 == 0) {
        dup2(fd[0], STDIN_FILENO);
        close(fd[0]);
        close(fd[1]);
        execvp(args2[0], args2);
        perror("mysh");
        exit(1);
    }

    // Induk: tutup kedua ujung pipa, lalu tunggu kedua anak selesai
    close(fd[0]);
    close(fd[1]);
    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);
}

// 5. Menjalankan perintah tunggal (mendukung redirect output '>')
void jalankan_perintah(char **args) {
    char *file_output = NULL;
    int syntax_error = 0;

    for (int j = 0; args[j] != NULL; j++) {
        if (strcmp(args[j], ">") == 0) {
            if (args[j + 1] == NULL) {
                printf("mysh: butuh nama file setelah >\n");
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
        int status;
        waitpid(pid, &status, 0);
    }
}

// Fungsi utama: hanya mengatur alur siklus shell
int main(void) {
    char baris[MAX_INPUT];
    char *args[MAX_ARGS];

    while (1) {
        printf("mysh> ");
        fflush(stdout);

        if (fgets(baris, sizeof(baris), stdin) == NULL) {
            printf("\nDadah..\n");
            break;
        }

        baris[strcspn(baris, "\n")] = '\0';
        pecah_input(baris, args);

        if (args[0] == NULL) {
            continue;
        }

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