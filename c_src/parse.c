#include <woody.h>

bool 	op_general_check(bool op_var) {
	return (op_var);
}

bool	op_verbose(int c, char **v, uint8_t *current_arg, _data* data) {
	if (op_general_check(data->input.verbose)) return false;
	data->input.verbose = true;
	return true;
}

bool 	op_type(int c, char **v, uint8_t *current_arg, _data* data) {
	if (op_general_check(data->input.isset_type)
		|| c - (*current_arg + 1) < 2) return false;

	(*current_arg)++;
	size_t	inp_size = wstrlen(v[*current_arg]);
	if (inp_size > 6) {
		fprintf(stderr, "dump \"executable type\": %s; try --help\n", v[*current_arg]);
		return false;
	}

	if (!wstrcmp(v[*current_arg], "elf") || !wstrcmp(v[*current_arg], "ELF"))
		data->input.etype = ELF;
	else if (!wstrcmp(v[*current_arg], "pe") || !wstrcmp(v[*current_arg], "PE"))
		data->input.etype = PE;
	else if (!wstrcmp(v[*current_arg], "MACH-O") || !wstrcmp(v[*current_arg], "mach-o"))
		data->input.etype = MACH_O;
	else {
		fprintf(stderr, "unsupported \"Executable Type\": %s; try --help\n", v[*current_arg]);
		return false;
	}
	data->input.isset_type = true;
	return true;
}

bool	op_architecture(int c, char **v, uint8_t *current_arg, _data* data) {
	if (op_general_check(data->input.isset_arch)
		|| c - (*current_arg + 1) < 2) return false;
	errno = 0;
	(*current_arg)++;
	char	*endptr;
	long	arch_nm = strtol(v[*current_arg], &endptr, 0xa);
	if (errno == ERANGE
		|| endptr == v[*current_arg] || *endptr != '\0'
		|| arch_nm <= 0 || arch_nm >= U08_MAX
		|| (arch_nm != 32 && arch_nm != 64)) {
		fprintf(stderr, "invalid \"Architecture\" value: %s; try --help.\n", v[*current_arg]);
		return false;
	}
	
	data->input.isset_arch = true;
	data->input.arch = arch_nm / 32 - 1;
	return true;
}

bool	op_key(int c, char **v, uint8_t *current_arg, _data*data) {
	if (op_general_check(data->input.isset_key)
		|| c - (*current_arg + 1) < 2) return false;

	(*current_arg)++;
	if (wstrlen(v[*current_arg]) != 0x10) {
		fprintf(stderr, "Invalid key, must be 16 in size\n");
		return false;
	}
	data->input.isset_key = true;
	wmemcpy((uint8_t*)data->input.key, v[*current_arg], 0x10);
	return true;
}

uint64_t _random64(void) {
    const char s[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    unsigned char b[8];
    uint64_t k = 0;
    int fd = open("/dev/urandom", O_RDONLY);
    if (fd < 0) {
		perror("open /dev/urandom"); 
		exit(EXIT_FAILURE);
	}
    if (read(fd, b, sizeof b) != sizeof b) {
        perror("read /dev/urandom");
        close(fd);
        exit(1);
    }
    close(fd);
    for (int i = 0; i < 8; i++)
        k = (k << 8) | (unsigned char)s[b[i] % (sizeof(s) - 1)];
    return k;
}

bool parse_params(uint64_t c, char **v, _data *data) {

	bool	valid_arg;
	char	possible_one_char_param[0x4];

	char	*one_char_args = "-v-t-a-k";
	char	*full_name_args[value_params_size] = { "--verbose", "--type", "--architecture", "--key" };
	bool	(*param_ops[value_params_size])(int, char**, uint8_t*, _data*) = { op_verbose, op_type, op_architecture, op_key };


	if (_unlikely_(c == 2 && (!wstrcmp(v[c-1], "-V") || !wstrcmp(v[c-1], "--version")))) {
		fprintf(stdout, "woody_woodpacker: %s\n", woody_version);
		return false;
	}
	else if (_unlikely_(c == 2 && (!wstrcmp(v[c-1], "-?") || !wstrcmp(v[c-1], "--help")))) {
		display_help();
		return false;
	}

	for (uint8_t current_arg = 1; current_arg < c - 1; current_arg+=1) {
		valid_arg = false;
		for (uint8_t current_possible_param = 0; current_possible_param < value_params_size; current_possible_param += 1) {
			possible_one_char_param[0] = one_char_args[current_possible_param*2];
			possible_one_char_param[1] = one_char_args[current_possible_param*2+1];
			possible_one_char_param[2] = '\0';
			if (!wstrcmp(v[current_arg], full_name_args[current_possible_param])
				|| !wstrcmp(v[current_arg], possible_one_char_param)) {
				valid_arg = param_ops[current_possible_param](c, v, &current_arg, data);
				if (!valid_arg)
					return false;
				break;
			}
		}
		if (!valid_arg) {
			fprintf(stderr, "Invalid argument \"%s\"; try --help.\n", v[current_arg]);
			return false;
		}
	}

	if (!data->input.isset_arch)
		data->input.arch = _64;
	if (!data->input.isset_key) {
		*(uint64_t*)data->input.key = _random64();
		*(uint64_t*)(data->input.key+0x2) =_random64();
		//*(uint64_t*)data->input.key = 0x1111111111111111;
		//*(uint64_t*)(data->input.key+0x2) = 0x1111111111111111;
	}

	return true;
}
