#include <woody.h>

void elf_outfile(_data *data) {
        data->_ofile = open(TPNAME, O_RDWR | O_CREAT, 0700);
        if (_unlikely_(data->_ofile < 0)) {
                perror("open");
                cleanup_lv1(data);
                exit(1);
        }

        size_t size = data->input.file_size + data->stub.file_size;
        data->output.file_size = lseek(data->_ofile, size-1, SEEK_SET);
        if (_unlikely_(data->output.file_size < 0)) {
                perror("lseek");
                cleanup_lv12(data);
                exit(1);
        }

        write(data->_ofile, "", 1);

        data->_omemptr = mmap(NULL, size, PROT_WRITE, MAP_SHARED, data->_ofile, 0);
        if (data->_omemptr == MAP_FAILED) {
                perror("mmap");
                cleanup_lv12(data);
                ft_unlink(TPNAME);
                exit(1);
        }
        close(data->_ofile);
}

void  elf_stub_prepare(_data* data) {
        data->stub._sfile = open(_likely_(data->input.arch == _64)
                        ? "./stubs_bin/stub_64.bin"
                        : "./stubs_bin/stub_32.bin" , O_RDONLY);

        if (data->stub._sfile == -1) {
                fprintf(stderr, "Stub code doesn't exist. Fuck off!\n");
                exit(1);
        }

        off_t length = lseek(data->stub._sfile, 0, SEEK_END);
        if (length <= 0) {
                fprintf(stderr, "just Fuck off!\n");
                close(data->stub._sfile);
                exit(1);
        }
        data->stub.file_size = (size_t)length;

	data->stub._smemptr = mmap(NULL, data->stub.file_size, PROT_READ | PROT_WRITE, MAP_PRIVATE, data->stub._sfile, 0);
        close(data->stub._sfile);
        if (data->stub._smemptr == MAP_FAILED) {
                fprintf(stderr, "mmap failed. Fuck off!\n");
                exit(1);
        }
}
