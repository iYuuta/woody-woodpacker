#include <woody.h>

int main(uint64_t c, uint64_t v) {

	if (c < 2 || c > 0xff) {
		print_usage(v);
		return 1;
	}
	
	_data data;
	wmemset(&data, 0, sizeof(_data));
	if (c >= 2 && !parse_params(c, (char**)v, &data)) 
		return 1;

	printf("arch: %s, etype: %s, verbose: %i\n", data.input.arch == _32 ? "32bit" : "64bit", data.input.etype == ELF ? "ELF" : data.input.etype == PE ? "PE" : data.input.etype == MACH_O ? "MACH-O" : "??", data.input.verbose);
}
