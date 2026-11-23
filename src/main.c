#include <woody.h>

bool validate_file_basic(char *path, _data *data) {
	data->_ifile = open(path, O_RDONLY, 0);
	if (_unlikely_(data->_ifile < 0)) {
		perror("open");
		return false;
	}

	uint8_t f_magic[0x4] = {0};
	if (_unlikely_(read(data->_ifile, f_magic, 4) != 4)) {
		cleanup_lv0(data);
		perror("read");
		return false;
	}

	uint8_t *smagics[0x3] = { ELF_MAGIC, PE_MAGIC, MACH_O_MAGIC };
	if (_unlikely_(wmemcmp(f_magic, smagics[data->input.etype], 4))) {
		fprintf(stderr, "Invalid File Type / Input Type Mismatch\n");
		cleanup_lv0(data);
		return false;
	}
	
	data->input.file_size = lseek(data->_ifile, 0, SEEK_END);
	if (_unlikely_(data->input.file_size < 0)) {
		perror("lseek");
		cleanup_lv0(data);
		return false;
	}

	data->input.file_size += 4;
	return true;
}

int main(uint64_t c, uint64_t v) {

	if (c < 2 || c > 0xff) {
		print_usage(v);
		return 1;
	}
	_data data;
	wmemset(&data, 0, sizeof(_data));
	if (c >= 2 && !parse_params(c, (char**)v, &data)) 
		return 1;

	if (!validate_file_basic(((char**)v)[c-1], &data))
		return 1;
	
	data._imemptr = mmap(NULL, data.input.file_size, PROT_READ, MAP_PRIVATE, data._ifile, 0);
	if (_unlikely_(data._imemptr == MAP_FAILED)) {
		cleanup_lv0(&data);
		perror("mmap");
		return 1;
	}
	close(data._ifile);
	
	switch (data.input.etype) {
		case ELF: return elf_pack_main(&data);
		case PE:  return pe_pack_main(&data);
		case MACH_O: return macho_pack_main(&data);
		default: break;
	}
}
