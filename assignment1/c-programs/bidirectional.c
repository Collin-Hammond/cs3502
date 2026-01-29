#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>

int main() {
    int pipe1[2]; // parent -> child
    int pipe2[2]; // child -> parent
    pid_t pid;
    char buf[100];

    if (pipe(pipe1) == -1) { perror("pipe1"); return 1; }
    if (pipe(pipe2) == -1) { perror("pipe2"); return 1; }

    pid = fork();
    if (pid == -1) { perror("fork"); return 1; }

    if (pid == 0) {
        // Child
        close(pipe1[1]); // close write end of pipe1
        close(pipe2[0]); // close read end of pipe2

        read(pipe1[0], buf, sizeof(buf));
        printf("Child got: %s\n", buf);

        const char *reply = "Hello from child!";
        write(pipe2[1], reply, strlen(reply) + 1);

        close(pipe1[0]);
        close(pipe2[1]);
        exit(0);
    } else {
        // Parent
        close(pipe1[0]); // close read end of pipe1
        close(pipe2[1]); // close write end of pipe2

        const char *msg = "Hello from parent!";
        write(pipe1[1], msg, strlen(msg) + 1);

        read(pipe2[0], buf, sizeof(buf));
        printf("Parent got: %s\n", buf);

        close(pipe1[1]);
        close(pipe2[0]);
        wait(NULL);
    }

    return 0;
}
