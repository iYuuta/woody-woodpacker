#include <woody.h>

void cleanup_lv0(_data *data) {
	close(data->_ifile);
}

void cleanup_lv1(_data *data) {
	munmap(data->_memptr, data->input.file_size);
}

void cleanup_lv2(_data *data) {
}
