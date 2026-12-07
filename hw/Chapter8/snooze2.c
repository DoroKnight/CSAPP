#include "csapp.h"
#include <stdlib.h>

void sigint_handler(int sig) {
    (void)sig;
}

unsigned int snooze(unsigned int secs);

int main(int argc, char *argv[]) {
    /* If the argc >= 3, Error */
    if (argc != 2) {
        printf("Illegal number of arguments.\n");
        exit(1);
    }
    /* Set the signal function */
    if(signal(SIGINT, sigint_handler) == SIG_ERR) {
        unix_error("signal error");
    }
    /* Call the snooze function */
    unsigned int secs = strtoul(argv[1], NULL, 10);
    snooze(secs);
    return 0;
}