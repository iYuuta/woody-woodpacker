#include <woody.h>

bool elf_encrypt(_data *data, void *stub_input) {
	_32stub_in *_32stub_input = (_32stub_in*)stub_input;
	_64stub_in *_64stub_input = (_64stub_in*)stub_input;
#define _dynStubG_(f) (_likely_(data->input.arch == _64) ? _64stub_input->f : _32stub_input->f)

	int64_t offset = _dynStubG_( c_foff );
	int64_t size = _dynStubG_( c_size );

	uint32_t v[2], key[4];
	uint64_t i = 0;

	wmemcpy((uint8_t*)key, (uint8_t*)data->input.key, 16);

	for (; i < size; i += 8) {
		wmemcpy((uint8_t*)v, data->_imemptr + offset + i, 8);
		encipher64(v, key);
		wmemcpy(data->_omemptr + offset + i, (uint8_t*)v, 8);
	}
	write(1, "key_value: ", 11);
	write(1, &data->input.key, 16);
	write(1, "\n", 1);
	return true;
}

void elf_inject(_data *data, uint16_t ph_entry, void *_stub_input, size_t highest_address) {
	Elf64_Ehdr *_64Ehdr = (Elf64_Ehdr*)data->_omemptr;
	Elf32_Ehdr *_32Ehdr = (Elf32_Ehdr*)data->_omemptr;
#define _dynEhdrGet_(f) (_likely_(data->input.arch == _64) ? _64Ehdr->f : _32Ehdr->f)
#define _dynEhdrSet_(f, v) (_likely_(data->input.arch == _64) ? (_64Ehdr->f=v) : (_32Ehdr->f=v))
	_32stub_in *_32stub = (_32stub_in*)_stub_input;
	_64stub_in *_64stub = (_64stub_in*)_stub_input;
#define _dynStubGet_(f) (_likely_(data->input.arch == _64) ? _64stub->f : _32stub->f)
#define _dynStubSet_(f, v) (_likely_(data->input.arch == _64) ? (_64stub->f=v) : (_32stub->f=v))
	uint8_t stub_size = _likely_(data->input.arch == _64) ? sizeof(_64stub_in) : sizeof(_32stub_in);
	uint8_t stub_c_foff_size = _likely_(data->input.arch == _64) ? sizeof(_64stub->c_foff) : sizeof(_32stub->c_foff);
	uint8_t stub_param_size = stub_size - stub_c_foff_size;

	uint64_t stub_vaddr = round_up_page_size(highest_address) + (data->input.file_size % 4096);

	if (_unlikely_(data->input.arch == _32 && stub_vaddr > UINT32_MAX)) {
		fprintf(stderr, "stub_vaddr overflows 32-bit address space. Fuck off!\n\n");
		munmap(data->stub._smemptr, data->stub.file_size);
		cleanup_lv13(data);
		ft_unlink(TPNAME);
		exit(1);
	}

	_dynStubSet_(s_vaddr, stub_vaddr);
	_dynStubSet_(p_entry, _dynEhdrGet_( e_entry ));

	wmemcpy(
		data->stub._smemptr + (data->stub.file_size - stub_param_size), 
		(uint8_t*)_stub_input + stub_c_foff_size,
		stub_param_size
	);

	Elf64_Phdr *_64Phdr_ph = (Elf64_Phdr*)(data->_omemptr + _64Ehdr->e_phoff + ph_entry*_64Ehdr->e_phentsize); 
	Elf32_Phdr *_32Phdr_ph = (Elf32_Phdr*)(data->_omemptr + _32Ehdr->e_phoff + ph_entry*_32Ehdr->e_phentsize);
#define _dynPhdrSet_(f, v) (_likely_(data->input.arch == _64) ? (_64Phdr_ph->f=v) : (_32Phdr_ph->f=v))

	_dynPhdrSet_(p_type, PT_LOAD);
	_dynPhdrSet_(p_offset, data->input.file_size);
	_dynPhdrSet_(p_flags, PF_R | PF_X);
	_dynPhdrSet_(p_vaddr, stub_vaddr);
	_dynPhdrSet_(p_paddr, stub_vaddr);
	_dynPhdrSet_(p_align, 0x1000);
	_dynPhdrSet_(p_filesz, data->stub.file_size);
	_dynPhdrSet_(p_memsz, data->stub.file_size);

	_dynEhdrSet_(e_entry, stub_vaddr);

	wmemcpy(data->_omemptr + data->input.file_size, data->stub._smemptr, data->stub.file_size);
	if (munmap(data->stub._smemptr, data->stub.file_size) != 0) {
		fprintf(stderr, "munmap failed. Fuck off!\n");
		cleanup_lv13(data);
		ft_unlink(TPNAME);
		exit(1);
	}
} 

bool elf_find_text_section(_data *data, void *stub_input) {
	Elf32_Ehdr *_32Ehdr = (Elf32_Ehdr*)data->_imemptr;
	Elf64_Ehdr *_64Ehdr = (Elf64_Ehdr*)data->_imemptr;
#define _dynEhdr_(f) (_likely_(data->input.arch == _64) ? _64Ehdr->f : _32Ehdr->f)
	Elf32_Shdr *_32Shdr;
	Elf64_Shdr *_64Shdr;
#define _dynShdr_(f) (_likely_(data->input.arch == _64) ? _64Shdr->f : _32Shdr->f)

	uint64_t e_shoff = _dynEhdr_(e_shoff);
	uint64_t e_shnum = _dynEhdr_(e_shnum);
	uint64_t e_shentsize = _dynEhdr_(e_shentsize);
	uint64_t e_shstrndx = _dynEhdr_(e_shstrndx);

	if (!e_shoff || !e_shnum || !e_shentsize
		|| e_shstrndx >= e_shnum
		|| e_shoff + e_shentsize*e_shnum > data->input.file_size) 
		return false;

	Elf32_Shdr *_32Strndx = (Elf32_Shdr*)(data->_imemptr + e_shoff + e_shentsize*_32Ehdr->e_shstrndx);
	Elf64_Shdr *_64Strndx = (Elf64_Shdr*)(data->_imemptr + e_shoff + e_shentsize*_64Ehdr->e_shstrndx);
#define _dynStrt_(i) (_likely_(data->input.arch == _64) \
		? (data->_imemptr + _64Strndx->sh_offset + i) \
		: (data->_imemptr + _32Strndx->sh_offset + i))

	for (uint16_t c_section = 0; c_section < e_shnum; c_section++) {
		_32Shdr = (Elf32_Shdr*)(data->_imemptr + e_shoff + c_section*e_shentsize);
		_64Shdr = (Elf64_Shdr*)(data->_imemptr + e_shoff + c_section*e_shentsize);
		if (_dynShdr_(sh_type) == SHT_PROGBITS && (_dynShdr_(sh_flags) & SHF_EXECINSTR)
			&& !wmemcmp(_dynStrt_( _dynShdr_(sh_name) ), ".text", 6)) {
			_32stub_in *_32stub_input = (_32stub_in*)stub_input;
			_64stub_in *_64stub_input = (_64stub_in*)stub_input;
#define _dynStub_(f, v) (_likely_(data->input.arch == _64) ? (_64stub_input->f = v) : (_32stub_input->f = v))
			_dynStub_(c_foff, _dynShdr_( sh_offset ) );
			_dynStub_(c_start, _dynShdr_( sh_addr ) );
			_dynStub_(c_size, round_up_64(_dynShdr_( sh_size )));
			fprintf(stdout, "found .text section\n");
			return elf_encrypt(data, stub_input);
		}
	}
	return false;
}

uint64_t elf_find_phdrs_vaddr(_data* data) {
	Elf64_Ehdr *_64Ehdr = (Elf64_Ehdr*)data->_imemptr;
	Elf32_Ehdr *_32Ehdr = (Elf32_Ehdr*)data->_imemptr;
#define _dynEhdr_(f) (_likely_(data->input.arch == _64) ? _64Ehdr->f : _32Ehdr->f)
	Elf64_Phdr *_64Phdr;
	Elf32_Phdr *_32Phdr;
#define _dynPhdr_(f) (_likely_(data->input.arch == _64) ? _64Phdr->f : _32Phdr->f)

	uint64_t e_phoff = _dynEhdr_( e_phoff );
	uint16_t e_phentsize = _dynEhdr_( e_phentsize );
	uint16_t e_phnum = _dynEhdr_( e_phnum );

	for (uint16_t c_ph=0; c_ph < e_phnum && c_ph < U16_MAX; c_ph++) {
		_64Phdr = (Elf64_Phdr*)(data->_imemptr + e_phoff + c_ph*e_phentsize);
		_32Phdr = (Elf32_Phdr*)(data->_imemptr + e_phoff + c_ph*e_phentsize);
		if (_dynPhdr_( p_type == PT_PHDR )) {
			return _dynPhdr_( p_vaddr );
		}
	}
	return false;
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

	data->input.arch = _dynEhdr_(e_ident[EI_CLASS]) - 1;

	uint16_t e_type = _dynEhdr_(e_type);
	uint64_t e_phoff = _dynEhdr_( e_phoff );
	uint16_t e_phentsize = _dynEhdr_( e_phentsize );
	uint16_t e_phnum = _dynEhdr_( e_phnum );
	uint64_t e_phvaddr = false;
	if (_unlikely_((e_type != ET_DYN && e_type != ET_EXEC)
				|| (!_dynEhdr_(e_entry) && e_type == ET_DYN)
				|| !e_phoff || !e_phentsize || !e_phnum
				|| e_phoff + e_phentsize*e_phnum > data->input.file_size)) {
		fprintf(stderr, "Elf is NOT Executable, ET_EXEC only!\n");
		cleanup_lv1(data);
		return 1;
	}
	elf_stub_prepare(data);
	elf_outfile(data);
	wmemcpy(data->_omemptr, data->_imemptr, data->input.file_size);

	Elf64_Phdr *_64Phdr;
	Elf32_Phdr *_32Phdr;
#define _dynPhdr_(f) (_likely_(data->input.arch == _64) ? _64Phdr->f : _32Phdr->f)
#define _dynPhdrS_(f,v) (_likely_(data->input.arch == _64) ? (_64Phdr->f=v) : (_32Phdr->f=v))
	_32stub_in _32stub_input = {_32Ehdr->e_entry, 0, 0, 0};
	_64stub_in _64stub_input = {_64Ehdr->e_entry, 0, 0, 0};
	wmemcpy(_32stub_input.key, data->input.key, 0x10);
	wmemcpy(_64stub_input.key, data->input.key, 0x10);

	bool code_found = elf_find_text_section(data,
		_likely_(data->input.arch == _64) ? (void*)&_64stub_input : (void*)&_32stub_input);

	if (!code_found)
		e_phvaddr = elf_find_phdrs_vaddr(data);
#define _dynSIn_(f,v) (_likely_(data->input.arch == _64) ? (_64stub_input.f = v) : (_32stub_input.f = v))
#define _CsegHdr_(m) ((_dynPhdr_( p_type ) == PT_LOAD) && ( ( _dynPhdr_( p_flags ) & (m) ) == (m) )\
		&& (!e_phvaddr || !( (e_phvaddr >= _dynPhdr_(p_vaddr)) && (e_phvaddr <= (_dynPhdr_(p_vaddr)+_dynPhdr_(p_memsz))) ))\
		&& !( (e_phoff >= _dynPhdr_(p_offset)) && (e_phoff <= (_dynPhdr_( p_offset )+_dynPhdr_(p_filesz))))\
		&& ( _dynPhdr_(p_offset) >= (_likely_(data->input.arch==_64) ? sizeof(Elf64_Ehdr) : sizeof(Elf32_Ehdr) ) ))
	{
		uint8_t segtypes_prefer_bitmap_magic = 0b000110001; // :0 PT_NULL, :4 PT_NOTE, :5 PT_SHLIB
		uint32_t counter = 0xf; // :0-15 rank, :16-31 target_ph_entry
		size_t highest_address = 0, seg_end;
#define _SnoPref_(t) (((t) == PT_GNU_PROPERTY) || ((t) == PT_GNU_RELRO))
		for (uint16_t c_ph=0; c_ph < e_phnum && c_ph < U16_MAX; c_ph++) {
			_64Phdr = (Elf64_Phdr*)(data->_imemptr + e_phoff + c_ph*e_phentsize);
			_32Phdr = (Elf32_Phdr*)(data->_imemptr + e_phoff + c_ph*e_phentsize);
			if (_dynPhdr_(p_type) == PT_LOAD) {
				seg_end = (size_t)_dynPhdr_(p_vaddr) + (size_t)_dynPhdr_(p_memsz);
				if (highest_address < seg_end)
					highest_address = seg_end;
			}
			if (!code_found && _CsegHdr_(PF_X | PF_R)) {
				_dynSIn_(c_foff, _dynPhdr_(p_offset));
				_dynSIn_(c_start, _dynPhdr_(p_vaddr));
				_dynSIn_(c_size, round_up_64(_dynPhdr_(p_memsz)));
				fprintf(stdout, "found code segment: %i\n", c_ph);
				code_found = elf_encrypt(data, _likely_(data->input.arch == _64) 
						? (void*)&_64stub_input : (void*)&_32stub_input);
			}
			else if ((1U << _dynPhdr_(p_type)) & segtypes_prefer_bitmap_magic) {
				if (_dynPhdr_(p_type) < (counter&0xffff))
					counter = (c_ph << 0x10) | _dynPhdr_(p_type);
			}
			else if ((counter&0xffff) == 0xf && _SnoPref_( _dynPhdr_( p_type ) ))
				counter = (c_ph << 0x10) | 0xe;
			_64Phdr = (Elf64_Phdr*)(data->_omemptr + e_phoff + c_ph*e_phentsize);
			_32Phdr = (Elf32_Phdr*)(data->_omemptr + e_phoff + c_ph*e_phentsize);
		}
		if ((counter & 0xffff) == 0xf || !code_found) {
			fprintf(stderr, "Could Not Work with this Elf!\n");
			cleanup_lv13(data);
			ft_unlink(TPNAME);
			return 1;
		}
		elf_inject(data, counter >> 0x10,
				_likely_(data->input.arch == _64) ? (void*)&_64stub_input : (void*)&_32stub_input,
				highest_address);
	}
	munmap(data->stub._smemptr, data->stub.file_size);
	cleanup_lv13(data);
	return 0;
}
