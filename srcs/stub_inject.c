#include "../includes/woody.h"

void load_stub(t_woody *w) {
    char path[] = "./stub/stub.bin";
    int fd;
    off_t size;

    fd = open(path, O_RDONLY);
    if (fd < 0) {
        write(2, "Error\n", 6);
        free(w->in.buf);
        exit(1);
    }
    size = lseek(fd, 0, SEEK_END);
    if (size < 0) {
        write(2, "Error\n", 6);
        free(w->in.buf);
        exit(1);
    }
    w->stub.bytes = malloc(size);
    if (w->stub.bytes == NULL) {
        write(2, "Error\n", 6);
        free(w->in.buf);
        exit(1);
    }
    w->stub.size = size;
    lseek(fd, 0, SEEK_SET);
    ssize_t bytes_read = read(fd, w->stub.bytes, size);
    if (bytes_read != size) {
        write(2, "Error\n", 6);
        free(w->in.buf);
        exit(1);
    }
    close(fd);
}

