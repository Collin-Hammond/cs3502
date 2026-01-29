#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <getopt.h>
#include <signal.h>

static volatile sig_atomic_t shutdown_flag = 0;
static volatile sig_atomic_t report_flag = 0;

static unsigned long long total_bytes = 0;

void handle_sigint(int sig) { (void)sig; shutdown_flag = 1; }
void handle_sigusr1(int sig) { (void)sig; report_flag = 1; }

int main(int argc, char *argv[]) {
    char *filename = NULL;
    int bufsize = 4096;

    int opt;
    while ((opt = getopt(argc, argv, "f:b:")) != -1) {
        switch (opt) {
            case 'f': filename = optarg; break;
            case 'b': bufsize = atoi(optarg); if (bufsize <= 0) bufsize = 4096; break;
            default:
                fprintf(stderr, "Usage: %s [-f file] [-b size]\n", argv[0]);
                return 1;
        }
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_sigint;
    sigaction(SIGINT, &sa, NULL);

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_sigusr1;
    sigaction(SIGUSR1, &sa, NULL);

    FILE *in = stdin;
    if (filename) {
        in = fopen(filename, "rb");
        if (!in) { perror("fopen"); return 1; }
    }

    char *buf = malloc(bufsize);
    if (!buf) { perror("malloc"); return 1; }

    while (!shutdown_flag) {
        size_t n = fread(buf, 1, bufsize, in);
        if (n > 0) {
            size_t w = fwrite(buf, 1, n, stdout);
            if (w != n) { perror("fwrite"); break; }
            total_bytes += n;
        }
        if (n < (size_t)bufsize) { // EOF or error
            if (feof(in)) break;
            if (ferror(in)) { perror("fread"); break; }
        }

        if (report_flag) {
            report_flag = 0;
            fprintf(stderr, "[producer] bytes_sent=%llu\n", total_bytes);
        }
    }

    if (report_flag) {
        report_flag = 0;
        fprintf(stderr, "[producer] bytes_sent=%llu\n", total_bytes);
    }

    free(buf);
    if (filename) fclose(in);
    fflush(stdout);
    return 0;
}
