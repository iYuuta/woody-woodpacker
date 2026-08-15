#include "../includes/woody.h"

void read_file(t_woody *w) {
    int fd;
    off_t size;

    fd = open(w->in.path, O_RDONLY);
    if (fd < 0) {
        write(2, "Error\n", 6);
        exit(1);
    }
    size = lseek(fd, 0, SEEK_END);
    if (size < 0) {
        write(2, "Error\n", 6);
        exit(1);
    }
    w->in.buf = malloc(size);
    if (w->in.buf == NULL) {
        write(2, "Error\n", 6);
        exit(1);
    }
    w->in.size = size;
    lseek(fd, 0, SEEK_SET);
    ssize_t bytes_read = read(fd, w->in.buf, size);
    if (bytes_read != size) {
        write(2, "Error\n", 6);
        exit(1);
    }
    close(fd);
}

