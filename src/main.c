#include <woody.h>

int main(uint64_t c, uint64_t v) {
	_data data;
	wmemset(&data, 0, sizeof(_data));

	if (c < 2 || c > 0xff) {
		print_usage(v);
		return 1;
	}
	
	if (c >= 2 && !parse_params(c, (char**)v, &data)) {
		display_help();
		return 1;
	}
}
