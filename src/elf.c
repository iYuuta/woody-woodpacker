#include <woody.h>

int elf_pack_main(_data *data) {
	if (data->_memptr[EI_DATA] != 1) {
		fprintf(stderr, "Elf is MSB. Fuck off!\n");
		cleanup_lv1(data);
		return 1;
	}

	Elf64_Ehdr *_64hdr = (Elf64_Ehdr*)data->_memptr;
	Elf32_Ehdr *_32hdr = (Elf32_Ehdr*)data->_memptr;
#define _dynhdr_(f) (_unlikely_(data->input.arch == _32) ? _32hdr->f : _64hdr->f)

	if (_dynhdr_(e_ident[EI_CLASS])-1 != data->input.arch) {
		fprintf(stderr, "Mismatched Architecture. See --help;\n");
		cleanup_lv1(data);
		return 1;
	}


	
	cleanup_lv1(data);
	return 0;
}
