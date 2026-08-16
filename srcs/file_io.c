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
    w->in.buff = malloc(size);
    if (w->in.buff == NULL) {
        write(2, "Error\n", 6);
        exit(1);
    }
    w->in.size = size;
    lseek(fd, 0, SEEK_SET);
    ssize_t bytes_read = read(fd, w->in.buff, size);
    if (bytes_read != size) {
        write(2, "Error\n", 6);
        exit(1);
    }
    close(fd);
}

void write_file(t_woody *w) {
    int fd;

    fd = open("woody", O_WRONLY | O_CREAT | O_TRUNC, 0755);
    if (fd < 0) {
        write(2, "Error\n", 6);
        free(w->in.buff);
        free(w->stub.bytes);
        exit(1);
    }
    ssize_t bytes_written = write(fd, w->in.buff, w->in.size);
    if (bytes_written != (ssize_t)w->in.size) {
        write(2, "Error\n", 6);
        free(w->in.buff);
        free(w->stub.bytes);
        exit(1);
    }
    close(fd);
}