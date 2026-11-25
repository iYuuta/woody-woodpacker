#include <woody.h>

void elf_outfile(_data *data) {
	data->_ofile = open(TPNAME, O_RDWR | O_CREAT | O_EXCL, 0700);
	if (_unlikely_(data->_ofile < 0)) {
		perror("open");
		cleanup_lv1(data);
		exit(1);
	}

	data->output.file_size = lseek(data->_ofile, data->input.file_size, SEEK_SET);
	if (_unlikely_(data->output.file_size < 0)) {
		perror("lseek");
		cleanup_lv2(data);
		exit(1);
	}

	write(data->_ofile, "", 1);

	data->_omemptr = mmap(NULL, data->input.file_size, PROT_WRITE, MAP_SHARED, data->_ofile, 0);
	if (data->_omemptr == MAP_FAILED) {
		perror("mmap");
		cleanup_lv12(data);
		exit(1);
	}
	close(data->_ofile);
}

bool elf_encrypt(_data *data, uint16_t c_ph_entry) {
	Elf64_Ehdr *_64Ehdr = (Elf64_Ehdr*)data->_imemptr;
	Elf32_Ehdr *_32Ehdr = (Elf32_Ehdr*)data->_imemptr;
	Elf64_Phdr *_64Phdr;
	Elf32_Phdr *_32Phdr;
#define _dynEhdr_(f) (_likely_(data->input.arch == _64) ? _64Ehdr->f : _32Ehdr->f)
#define _dynPhdr_(f) (_likely_(data->input.arch == _64) ? _64Phdr->f : _32Phdr->f)

	uint64_t e_entry = _dynEhdr_(e_entry);

	fprintf(stdout, "%i: code segment, %lx\n", c_ph_entry, e_entry);
	return true;
}

void elf_inject(_data *data, uint16_t ph_entry) {
	Elf64_Ehdr *_64Ehdr = (Elf64_Ehdr*)data->_imemptr;
	Elf32_Ehdr *_32Ehdr = (Elf32_Ehdr*)data->_imemptr;
#define _dynEhdr_(f) (_likely_(data->input.arch == _64) ? _64Ehdr->f : _32Ehdr->f)

	uint64_t e_entry = _dynEhdr_(e_entry);

	fprintf(stdout, "%i: code segment, %lx\n", c_ph_entry, e_entry);

	fprintf(stdout, "_exper1: Target PH entry: %i\n", ph_entry);
}

int elf_pack_main(_data *data) {
	if (data->_imemptr[EI_DATA] != 1) {
		fprintf(stderr, "Elf is MSB. Fuck off!\n");
		cleanup_lv1(data);
		return 1;
	}
	Elf64_Ehdr *_64Ehdr = (Elf64_Ehdr*)data->_imemptr;
	Elf32_Ehdr *_32Ehdr = (Elf32_Ehdr*)data->_imemptr;
#define _dynEhdr_(f) (_likely_(data->input.arch == _64) ? _64Ehdr->f : _32Ehdr->f)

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
	elf_outfile(data);
	wmemcpy(data->_omemptr, data->_imemptr, e_phoff);

	Elf64_Phdr *_64Phdr;
	Elf32_Phdr *_32Phdr;
#define _dynPhdr_(f) (_likely_(data->input.arch == _64) ? _64Phdr->f : _32Phdr->f)
#define _CsegHdr_(m) ((_dynPhdr_( p_type ) == PT_LOAD) && ( ( _dynPhdr_( p_flags ) & (m) ) == (m) ))
	{
		uint8_t segtypes_prefer_bitmap_magic = 0b000110001; // :0 PT_NULL, :4 PT_NOTE, :5 PT_SHLIB
		uint32_t counter = 0xf; // :0-15 rank, :16-31 target_ph_entry
		bool code_found = false;
#define _SnoPref_(t) (((t) == PT_GNU_PROPERTY) || ((t) == PT_GNU_RELRO))

		for (uint16_t c_ph=0; c_ph < e_phnum && c_ph < U16_MAX; c_ph++) {
			_64Phdr = (Elf64_Phdr*)(data->_imemptr + e_phoff + c_ph*e_phentsize);
			_32Phdr = (Elf32_Phdr*)(data->_imemptr + e_phoff + c_ph*e_phentsize);
			if (!code_found && _CsegHdr_(PF_X | PF_R)) 
				code_found = elf_encrypt(data, c_ph);
			else if ((1U << _dynPhdr_(p_type)) & segtypes_prefer_bitmap_magic) {
				if (_dynPhdr_(p_type) < (counter&0xffff))
					counter = (c_ph << 0x10) | _dynPhdr_(p_type);
			}
			else if ((counter&0xffff) == 0xf && _SnoPref_( _dynPhdr_( p_type ) ))
				counter = (c_ph << 0x10) | 0xe;
			wmemcpy(data->_omemptr + e_phoff + c_ph*e_phentsize,
				data->_imemptr + e_phoff + c_ph*e_phentsize, e_phentsize);
		}
		if ((counter & 0xffff) == 0xf || !code_found) {
			fprintf(stderr, "Could Not Work with this Elf!\n");
			cleanup_lv13(data);
			return 1;
		}
		elf_inject(data, counter >> 0x10);
	}

	cleanup_lv13(data);
	return 0;
}
