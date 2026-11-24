#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

static struct termios original;
static int terminal_changed;

static void restore_terminal(void)
{
    if (terminal_changed) {
        tcsetattr(STDIN_FILENO, TCSANOW, &original);
    }
}

static void terminate(int signal_number)
{
    restore_terminal();
    _exit(128 + signal_number);
}

int main(void)
{
    sigset_t signals;
    sigemptyset(&signals);
    sigaddset(&signals, SIGINT);
    sigaddset(&signals, SIGQUIT);
    sigaddset(&signals, SIGALRM);

    if (sigprocmask(SIG_BLOCK, &signals, NULL) == -1) {
        perror("sigprocmask");
        return EXIT_FAILURE;
    }

    struct sigaction action = {0};
    action.sa_handler = SIG_DFL;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGINT, &action, NULL) == -1 ||
        sigaction(SIGQUIT, &action, NULL) == -1 ||
        sigaction(SIGALRM, &action, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }
    action.sa_handler = terminate;
    if (sigaction(SIGTERM, &action, NULL) == -1 ||
        sigaction(SIGHUP, &action, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    if (isatty(STDIN_FILENO)) {
        if (tcgetattr(STDIN_FILENO, &original) == -1) {
            perror("tcgetattr");
            return EXIT_FAILURE;
        }
        if (atexit(restore_terminal) != 0) {
            return EXIT_FAILURE;
        }
        struct termios quiet = original;
        quiet.c_lflag &= ~(ECHO | ECHONL);
        terminal_changed = 1;
        if (tcsetattr(STDIN_FILENO, TCSANOW, &quiet) == -1) {
            perror("tcsetattr");
            return EXIT_FAILURE;
        }
    }

    alarm(5);
    unsigned long count = 0;
    for (;;) {
        int signal_number;
        int error = sigwait(&signals, &signal_number);
        if (error != 0) {
            fprintf(stderr, "sigwait: %s\n", strerror(error));
            return EXIT_FAILURE;
        }

        if (signal_number == SIGQUIT || signal_number == SIGALRM) {
            alarm(0);
            printf("\nBells: %lu\n", count);
            return fflush(stdout) == EOF ? EXIT_FAILURE : EXIT_SUCCESS;
        }

        if (putchar('\a') == EOF || fflush(stdout) == EOF) {
            perror("stdout");
            return EXIT_FAILURE;
        }
        ++count;
        alarm(5);
    }
}
