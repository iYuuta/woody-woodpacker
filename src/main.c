#include <woody.h>

bool validate_file_basic(char **v, _data *data) {
	data->_ifile = open(v[1], O_RDONLY, 0);
	if (data->_ifile < 0) {
		perror("open");
		return false;
	}

	uint8_t f_magic[0x4] = {0};
	if (read(data->_ifile, f_magic, 4) != 4) {
		close(data->_ifile);
		perror("read");
		return false;
	}

	uint8_t *smagics[0x3] = { ELF_MAGIC, PE_MAGIC, MACH_O_MAGIC };
	if (wmemcmp(f_magic, smagics[data->input.etype], 4)) {
		fprintf(stderr, "Invalid File Type / Input Type Mismatch\n");
		close(data->_ifile);
		return false;
	}
	
	if (lseek(data->_ifile, 0, SEEK_SET) < 0) {
		perror("lseek");
		close(data->_ifile);
		return false;
	}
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

	/*printf("arch: %s, etype: %s, verbose: %i\n",
		data.input.arch == _32 ? "32bit" : "64bit",
		data.input.etype == ELF ? "ELF" : data.input.etype == PE ? "PE" : data.input.etype == MACH_O ? "MACH-O" : "??",
		data.input.verbose);
		*/

	if (!validate_file_basic((char**)v, &data))
		return 1;

	close(data._ifile);
}
