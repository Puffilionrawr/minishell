#include <stdio.h>
#include <string.h>
#include <stdlib.h>    // exit()
#include <unistd.h>    // fork(), execvp()
#include <sys/wait.h>  // waitpid()

int main(void) {
    char baris[100];

    while (1) {
        printf("mysh> ");
        fflush(stdout);

        if (fgets(baris, sizeof(baris), stdin) == NULL) {
            printf("\nDadah..\n");
            break;
        }

        // Hapus karakter newline '\n' di akhir input
        baris[strcspn(baris, "\n")] = '\0';

        // Abaikan jika pengguna hanya menekan Enter
        if (baris[0] == '\0') {
            continue;
        }

        // v1 hanya mendukung satu kata perintah tanpa argumen
        char *args[] = {baris, NULL};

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