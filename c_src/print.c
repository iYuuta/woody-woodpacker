#include <woody.h>

void print_usage(uint64_t v) {
	fprintf(stderr, "Usage\n %s [OPTIONS] <Etarget>\n", v ? *(char**)v : PNAME);
}

void display_help() {
	print_usage(0x0);
	fprintf(stdout, "\nOptions:\n");
	fprintf(stdout, " <Etarget>               path to an executable target file\n");
	fprintf(stdout, " -t --type <T>           target file type, <T> is either elf, PE, MACH-O\n");
	fprintf(stdout, "                         default is elf\n");
	fprintf(stdout, " -a --architecture <A>   target arch, <A> is either 32 or 64\n");
	fprintf(stdout, "                         default is 64bit\n");
	fprintf(stdout, " -k --key <K>            16-byte key for the encryption algo\n\n");
	fprintf(stdout, " -V --version            prints versoin and exits\n");
	fprintf(stdout, " -v --verbose            be verbose\n");
	fprintf(stdout, " -? --help               displays this help and exits\n\n");
}
