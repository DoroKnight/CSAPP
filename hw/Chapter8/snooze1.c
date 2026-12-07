#include <unistd.h>
#include <stdio.h>

/**
 * snooze: an interface of sleep function
 * Sleep for n seconds, then print the actual time slept.
 */
unsigned int snooze(unsigned int secs) {
    unsigned int left_time = sleep(secs);
    printf("Slept for %d of %d secs\n", secs - left_time, secs);
    return left_time;
}