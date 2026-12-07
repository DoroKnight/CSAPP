#include <stdio.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/mman.h>
#include <errno.h>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        fprintf(stderr, "the argument's number must be 2.");
        return 1;
    }
    /* Open the file */
    int fd = open(argv[1], O_RDONLY);
    if (fd == -1) {
        perror("OPENFILE");
        return 1;
    }
    /* Get the status and size of file */
    struct stat st;
    if (fstat(fd, &st) == -1) {
        perror("fstat");
        return 1;
    }
    if (st.st_size == 0) {
        close(fd);
        return 0;
    }
    /* Map the file in stdout */
    void *buf = mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (buf == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    ssize_t wd_token = 0;
    while (st.st_size - wd_token != 0) {
        ssize_t n = write(STDOUT_FILENO, (const char*)buf + wd_token, st.st_size - wd_token);
        if (n == -1) {
            if (errno != EINTR)
                continue;
            perror("write");
            return 1;
        }
        if (n == 0) {
            fputs("write: no bytes written\n", stderr);
            return 1;
        }
        wd_token += n;
    }
    return 0;
}