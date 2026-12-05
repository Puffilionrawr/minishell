#include <stdio.h>
#include <string.h>
#include <stdlib.h>    // exit()
#include <unistd.h>    // fork(), execvp(), chdir(), dup2(), close()
#include <sys/wait.h>  // waitpid()
#include <fcntl.h>     // open(), O_WRONLY, O_CREAT, O_TRUNC

int main(void) {
    char baris[1024];
    char *args[64];

    while (1) {
        printf("mysh> ");
        fflush(stdout);

        if (fgets(baris, sizeof(baris), stdin) == NULL) {
            printf("\nDadah..\n");
            break;
        }

        // Hapus karakter newline '\n' di akhir input
        baris[strcspn(baris, "\n")] = '\0';

        // Pecah input menjadi array kata (token)
        int i = 0;
        char *token = strtok(baris, " \t");
        while (token != NULL && i < 63) {
            args[i] = token;
            i++;
            token = strtok(NULL, " \t");
        }
        args[i] = NULL;

        if (args[0] == NULL) {
            continue;
        }

        // Perintah bawaan (built-in)
        if (strcmp(args[0], "exit") == 0) {
            printf("Dadah..\n");
            break;
        }

        if (strcmp(args[0], "cd") == 0) {
            if (args[1] == NULL) {
                printf("mysh: butuh argumen folder\n");
            } else if (chdir(args[1]) != 0) {
                perror("cd");
            }
            continue;
        }

        // Cek apakah ada simbol redirect output '>'
        char *file_output = NULL;
        int syntax_error = 0;

        for (int j = 0; args[j] != NULL; j++) {
            if (strcmp(args[j], ">") == 0) {
                if (args[j + 1] == NULL) {
                    printf("mysh: butuh nama file setelah >\n");
                    syntax_error = 1;
                } else {
                    file_output = args[j + 1];
                    args[j] = NULL; // Potong argumen sebelum '>'
                }
                break;
            }
        }

        if (syntax_error) {
            continue;
        }

        if (args[0] == NULL) {
            printf("mysh: tidak ada perintah sebelum >\n");
            continue;
        }

        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
        } else if (pid == 0) {
            // Jika ada redirect, arahkan STDOUT ke file tujuan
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

    return 0;
}