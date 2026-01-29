#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <getopt.h>
#include <signal.h>

static volatile sig_atomic_t shutdown_flag = 0;
static volatile sig_atomic_t report_flag = 0;

static unsigned long long line_count = 0;
static unsigned long long char_count = 0;

void handle_sigint(int sig) { (void)sig; shutdown_flag = 1; }
void handle_sigusr1(int sig) { (void)sig; report_flag = 1; }

static void print_stats(void) {
    fprintf(stderr, "[consumer] lines=%llu chars=%llu\n", line_count, char_count);
}

int main(int argc, char *argv[]) {
    unsigned long long max_lines = 0; // 0 means no limit
    int verbose = 0;

    int opt;
    while ((opt = getopt(argc, argv, "n:v")) != -1) {
        switch (opt) {
            case 'n': max_lines = strtoull(optarg, NULL, 10); break;
            case 'v': verbose = 1; break;
            default:
                fprintf(stderr, "Usage: %s [-n max_lines] [-v]\n", argv[0]);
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

    char *line = NULL;
    size_t cap = 0;

    while (!shutdown_flag) {
        ssize_t n = getline(&line, &cap, stdin);
        if (n == -1) break; // EOF or error

        char_count += (unsigned long long)n;
        line_count++;

        if (verbose) {
            fwrite(line, 1, (size_t)n, stdout);
        }

        if (report_flag) {
            report_flag = 0;
            print_stats();
        }

        if (max_lines > 0 && line_count >= max_lines) break;
    }

    print_stats();
    free(line);
    fflush(stdout);
    return 0;
}
