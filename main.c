#include <stdio.h>
#include <string.h>
#include <stdlib.h>    // exit()
#include <unistd.h>    // fork(), execvp(), chdir()
#include <sys/wait.h>  // waitpid()

int main(void) {
    char baris[100];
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

        // Pecah input menjadi array kata (token) berdasarkan spasi dan tab
        int i = 0;
        char *token = strtok(baris, " \t");
        while (token != NULL && i < 63) {
            args[i] = token;
            i++;
            token = strtok(NULL, " \t");
        }
        args[i] = NULL;

        // Abaikan jika input kosong atau hanya berisi spasi/tab
        if (args[0] == NULL) {
            continue;
        }

        // Perintah bawaan (built-in) harus dijalankan di proses induk sebelum fork()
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

        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
        } else if (pid == 0) {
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