#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>

int main() {
    int pipefd[2];
    pid_t pid;
    char buffer[100];
    char *message = "Hello from parent!";
    int returnstatus;

    returnstatus = pipe(pipefd);

    if (returnstatus == -1) {
         printf("Unable to create pipe\n");
         return 1;
    }

    pid = fork();      // fork process

    if (pid == 0) {
        // child (reads)
        close(pipefd[1]);                 // close write end
        read(pipefd[0], buffer, 100);     // read message
        printf("Child received: %s\n", buffer);
        close(pipefd[0]);
    } else {
        // parent (writes)
        close(pipefd[0]);                 // close read end
        write(pipefd[1], message, strlen(message) + 1);
        close(pipefd[1]);
        wait(NULL);
    }

    return 0;
}
