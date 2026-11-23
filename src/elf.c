#include <woody.h>

int elf_pack_main(_data *data) {
	if (data->_memptr[EI_DATA] != 1) {
		fprintf(stderr, "Elf is MSB. Fuck off!\n");
		cleanup_lv1(data);
		return 1;
	}

	Elf64_Ehdr *_64Ehdr = (Elf64_Ehdr*)data->_memptr;
	Elf32_Ehdr *_32Ehdr = (Elf32_Ehdr*)data->_memptr;
#define _dynEhdr_(f) (_unlikely_(data->input.arch == _32) ? _32Ehdr->f : _64Ehdr->f)

	if (_unlikely_(_dynEhdr_(e_ident[EI_CLASS])-1 != data->input.arch)) {
		fprintf(stderr, "Mismatched Architecture. See --help;\n");
		cleanup_lv1(data);
		return 1;
	}

	uint16_t e_type = _dynEhdr_(e_type);
	uint64_t e_phoff = _dynEhdr_( e_phoff );
	uint16_t e_phentsize = _dynEhdr_( e_phentsize );
	uint16_t e_phnum = _dynEhdr_( e_phnum );
	if (_unlikely_((e_type != ET_DYN && e_type != ET_EXEC)
			|| !e_phoff || !e_phentsize || !e_phnum)) {
		fprintf(stderr, "Elf is NOT un Executable/Shared-Obj\n");
		cleanup_lv1(data);
		return 1;
	}

	Elf64_Phdr *_64Phdr = (Elf64_Phdr*)(data->_memptr + e_phoff);
	Elf32_Phdr *_32Phdr = (Elf32_Phdr*)(data->_memptr + e_phoff);
#define _dynPhdr_(f) (_unlikely_(data->input.arch == _32) ? _32Phdr->f : _64Ehdr->f)
	
	cleanup_lv1(data);
	return 0;
}
