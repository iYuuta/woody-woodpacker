#include <woody.h>

bool validate_file_basic1(char **v, _data *data) {
	struct stat statbuf;
	wmemset(&statbuf, 0, sizeof(statbuf));
	if (stat(v[1], &statbuf)) {
		perror("stat");
		return false;
	}
	if (!S_ISREG(statbuf.st_mode)) {
		fprintf(stderr, "this is no regular file: \"%s\"\n", v[1]);
		return false;
	}
	if ((statbuf.st_mode & (S_IXUSR | S_IXGRP | S_IXOTH)) == 0) {
		fprintf(stderr, "this is no executable: \"%s\"\n", v[1]);
		return false;
	}
	return true;
}

bool validate_file_basic(char **v, _data *data) {
	errno = 0;
	data->_ifile = open(v[1], O_RDONLY, 0);
	if (data->_ifile < 0) {
		perror("open");
		return false;
	}

	uint8_t f_magic[0x4];
	if (read(data->_ifile, f_magic, 4) != 4) {
		perror("read");
		close(data->_ifile);
		return false;
	}

	switch (data->input.etype) {
		case ELF:
			if (wmemcmp(f_magic, "\x7f\x45\x4c\x46", 4)/* || !elf_validate(data)*/) {
				fprintf(stderr, "not a valid elf\n");
				close(data->_ifile);
				return false;
			}
			break;
		case PE:
			if (wmemcmp(f_magic, "\x50\x45\x00\x00", 4)/* || !pe_validate(data)*/) {
				fprintf(stderr, "not a valid PE\n");
				close(data->_ifile);
				return false;
			}
			break;
		case MACH_O:
			if (wmemcmp(f_magic, "\xfe\xed\xfa\xce", 4)/* || !macho_validate(data)*/) {
				fprintf(stderr, "not a valid mach-o\n");
				close(data->_ifile);
				return false;
			}
			break;
		default: break;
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

	printf("arch: %s, etype: %s, verbose: %i\n",
		data.input.arch == _32 ? "32bit" : "64bit",
		data.input.etype == ELF ? "ELF" : data.input.etype == PE ? "PE" : data.input.etype == MACH_O ? "MACH-O" : "??",
		data.input.verbose);

	if (!validate_file_basic((char**)v, &data))
		return 1;

	close(data._ifile);
}
