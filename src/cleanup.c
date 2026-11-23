#include <woody.h>

void cleanup_lv0(_data *data) {
	close(data->_ifile);
}

void cleanup_lv1(_data *data) {
	munmap(data->_imemptr, data->input.file_size);
}

void cleanup_lv2(_data *data) {
	close(data->_ofile);
}

void cleanup_lv3(_data *data) {
	munmap(data->_omemptr, data->output.file_size);
}

void cleanup_lv01(_data *data) {
	cleanup_lv0(data);
	cleanup_lv1(data);
}

void cleanup_lv23(_data *data) {
	cleanup_lv3(data);
	cleanup_lv3(data);
}

void cleanup_lv13(_data *data) {
	cleanup_lv1(data);
	cleanup_lv3(data);
}

void cleanup_lv12(_data *data) {
	cleanup_lv1(data);
	cleanup_lv2(data);
}
