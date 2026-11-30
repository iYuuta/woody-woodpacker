#include <woody.h>

void elf_outfile(_data *data) {
	data->_ofile = open(TPNAME, O_RDWR | O_CREAT, 0700);
	if (_unlikely_(data->_ofile < 0)) {
		perror("open");
		cleanup_lv1(data);
		exit(1);
	}

	size_t size = data->input.file_size + data->stub.file_size;
	printf("outfile_size: %lu\n", size);
	data->output.file_size = lseek(data->_ofile, size-1, SEEK_SET);
	if (_unlikely_(data->output.file_size < 0)) {
		perror("lseek");
		cleanup_lv2(data);
		exit(1);
	}

	write(data->_ofile, "", 1);

	data->_omemptr = mmap(NULL, size, PROT_WRITE, MAP_SHARED, data->_ofile, 0);
	if (data->_omemptr == MAP_FAILED) {
		perror("mmap");
		cleanup_lv12(data);
		exit(1);
	}
	/*if (mprotect(data->_omemptr, size, PROT_READ|PROT_WRITE|PROT_EXEC)) {
		perror("mprotect");
		cleanup_lv12(data);
		exit(1);
	}*/
	close(data->_ofile);
}

void encipher(unsigned int num_rounds, uint32_t v[2], uint32_t key[4]) {
	unsigned int i;
	uint32_t v0=v[0], v1=v[1], sum=0, delta=0x9E3779B9;
	for (i=0; i < num_rounds; i++) {
		v0 += (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + key[sum & 3]);
		sum += delta;
		v1 += (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + key[(sum>>11) & 3]);
	}
	v[0]=v0; v[1]=v1;
}

void decipher(unsigned int num_rounds, uint32_t v[2], uint32_t const key[4]) {
    unsigned int i;
    uint32_t v0=v[0], v1=v[1], delta=0x9E3779B9, sum=delta*num_rounds;
    for (i=0; i < num_rounds; i++) {
        v1 -= (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + key[(sum>>11) & 3]);
        sum -= delta;
        v0 -= (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + key[sum & 3]);
    }
    v[0]=v0; v[1]=v1;
}

extern void encipher64(unsigned int, uint32_t*, uint32_t*);

bool elf_encrypt(_data *data, void *stub_input) {
	_32stub_in *_32stub_input = (_32stub_in*)stub_input;
	_64stub_in *_64stub_input = (_64stub_in*)stub_input;
#define _dynStubG_(f) (_likely_(data->input.arch == _64) ? _64stub_input->f : _32stub_input->f)

	int64_t offset = _dynStubG_( c_foff );
	int64_t size = _dynStubG_( c_size );

	uint32_t v[2], key[4];
	uint64_t i = 0;

	wmemcpy((uint8_t*)key, (uint8_t*)data->input.key, 16);
	printf("ELF_ENCRYPT: key: %lx, %lx\n", *(uint64_t*)&key[0], *(uint64_t*)&key[2]);

	for (; i < size; i += 8) {
		wmemcpy((uint8_t*)v, data->_imemptr + offset + i, 8);
		encipher(0x40, v, key);
		wmemcpy(data->_omemptr + offset + i, (uint8_t*)v, 8);
	}

	return true;
}

void  elf_stub_prepare(_data* data) {
	data->stub._sfile = open(_likely_(data->input.arch == _64)
			? "./stubs_bin/stub_64.bin"
			: "./stubs_bin/stub_32.bin" , O_RDONLY);

	if (data->stub._sfile == -1) {
		fprintf(stderr, "Stub code doesn't exist. Fuck off!\n");
		exit(1);
	}

	off_t length = lseek(data->stub._sfile, 0, SEEK_END);
	if (length <= 0) {
		fprintf(stderr, "just Fuck off!\n");
		close(data->stub._sfile);
		exit(1);
	}
	data->stub.file_size = (size_t)length;

	data->stub._smemptr = mmap(NULL, data->stub.file_size, PROT_READ | PROT_WRITE, MAP_PRIVATE, data->stub._sfile, 0);
	close(data->stub._sfile);
	if (data->stub._smemptr == MAP_FAILED) {
		fprintf(stderr, "mmap failed. Fuck off!\n");
		exit(1);
	}
}

size_t round_up_page_size(size_t addr) {

	if (addr % 4096 == 0)
		return addr;
	return addr + (4096 - (addr % 4096));
}

void elf_inject(_data *data, uint16_t ph_entry, void *_stub_input, size_t highest_address) {
	Elf64_Ehdr *_64Ehdr = (Elf64_Ehdr*)data->_imemptr;
	Elf32_Ehdr *_32Ehdr = (Elf32_Ehdr*)data->_imemptr;

#define _dynEhdr_(f) (_likely_(data->input.arch == _64) ? _64Ehdr->f : _32Ehdr->f)

	bool is_64 = (data->input.arch == _64);
	uint64_t e_entry = _dynEhdr_(e_entry);

	//void *ptr = load_stub(is_64 ? "./asm/stub_64.bin" : "./asm/stub_32.bin", &size);
	void *ptr = data->stub._smemptr;
	size_t size = data->stub.file_size;

	size_t stub_vaddr = round_up_page_size(highest_address) + (data->input.file_size % 4096);

	printf("HIGHET_ADDR: %lX, STUB_VADDR: %lX\n, STUB_SIZE: %lX\n", highest_address, stub_vaddr, stub_vaddr - highest_address);
	if (!is_64 && stub_vaddr > UINT32_MAX) {
		fprintf(stderr, "stub_vaddr overflows 32-bit address space. Fuck off!\n\n");
		munmap(ptr, size);
		cleanup_lv1(data);
		exit(1);
	}   

	//void *outfile = tmp_elf_outfile(data, data->input.file_size + size);
	void *outfile = data->_omemptr;
	
	if (is_64) {
		int64_t entry_delta = (int64_t)_64Ehdr->e_entry - (int64_t)stub_vaddr;
		printf("P_ENTRY: %lX, REL: %lX\n", entry_delta, entry_delta + stub_vaddr);
		wmemcpy((unsigned char *)(ptr) + (size - 8), (unsigned char *)&entry_delta, 8);

		Elf64_Phdr *_64Phdr_stub = (Elf64_Phdr*)(outfile + _64Ehdr->e_phoff + ph_entry*_64Ehdr->e_phentsize);    
		_64Phdr_stub->p_type = PT_LOAD;
		_64Phdr_stub->p_offset = data->input.file_size;
		_64Phdr_stub->p_flags = PF_R | PF_X;
		_64Phdr_stub->p_vaddr = stub_vaddr;
		_64Phdr_stub->p_paddr = stub_vaddr;
		_64Phdr_stub->p_align = 0x1000;
		_64Phdr_stub->p_filesz = size;
		_64Phdr_stub->p_memsz = size;
		Elf64_Ehdr *elf_header = (Elf64_Ehdr *)outfile;
		elf_header->e_entry = stub_vaddr;

	} else {
		Elf32_Ehdr *elf_header = (Elf32_Ehdr *)data->_omemptr;
		_32stub_in *_32stub = (_32stub_in*)_stub_input;

		_32stub->s_vaddr = stub_vaddr;
		_32stub->p_entry = elf_header->e_entry;
		printf("P_ENTRY: %X, REL: %lX\n", _32stub->p_entry, _32stub->p_entry + stub_vaddr);
		wmemcpy(ptr + (size - 32), (uint8_t*)_stub_input + 4, 32);

		Elf32_Phdr *_32Phdr_stub = (Elf32_Phdr*)(data->_omemptr + _32Ehdr->e_phoff + ph_entry*_32Ehdr->e_phentsize);
		_32Phdr_stub->p_type = PT_LOAD;
		_32Phdr_stub->p_offset = data->input.file_size;
		_32Phdr_stub->p_flags = PF_R | PF_X | PF_W;
		_32Phdr_stub->p_vaddr = stub_vaddr;
		_32Phdr_stub->p_paddr = stub_vaddr;
		_32Phdr_stub->p_align = 0x1000;
		_32Phdr_stub->p_filesz = size;
		_32Phdr_stub->p_memsz = size;

		elf_header->e_entry = (Elf32_Addr)stub_vaddr;
	}

	wmemcpy(data->_omemptr + data->input.file_size, ptr, size);
	if (munmap(ptr, size) != 0) {
		fprintf(stderr, "munmap failed. Fuck off!\n");
		cleanup_lv1(data);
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

	if (!e_shoff || !e_shnum || !e_shentsize) 
		return false;

	Elf32_Shdr *_32Strndx = (Elf32_Shdr*)(data->_imemptr + e_shoff + e_shentsize*_32Ehdr->e_shstrndx);
	Elf64_Shdr *_64Strndx = (Elf64_Shdr*)(data->_imemptr + e_shoff + e_shentsize*_64Ehdr->e_shstrndx);
#define _dynStrt_(i) (_likely_(data->input.arch == _64) \
		? (data->_imemptr + _64Strndx->sh_offset + i) \
		: (data->_imemptr + _32Strndx->sh_offset + i))

	for (uint16_t c_section = 0; c_section < e_shnum; c_section++) {
		_32Shdr = (Elf32_Shdr*)(data->_imemptr + e_shoff + c_section*e_shentsize);
		_64Shdr = (Elf64_Shdr*)(data->_imemptr + e_shoff + c_section*e_shentsize);
		printf("%i:[%s]\n", c_section, _dynStrt_(_dynShdr_(sh_name)));
		if (_dynShdr_(sh_type) == SHT_PROGBITS && (_dynShdr_(sh_flags) & SHF_EXECINSTR)
			&& !wmemcmp(_dynStrt_( _dynShdr_(sh_name) ), ".text", 6)) {
			_32stub_in *_32stub_input = (_32stub_in*)stub_input;
			_64stub_in *_64stub_input = (_64stub_in*)stub_input;
#define _dynStub_(f, v) (_likely_(data->input.arch == _64) ? (_64stub_input->f = v) : (_32stub_input->f = v))
			_dynStub_(c_foff, _dynShdr_( sh_offset ) );
			_dynStub_(c_start, _dynShdr_( sh_addr ) );
			_dynStub_(c_size, _dynShdr_( sh_size ) );
			//_dynStub_(c_size, 0x10 );
			printf("FOUND IT!\n");
			return elf_encrypt(data, stub_input);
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

#define _dynSIn_(f, v) (_likely_(data->input.arch == _64) ? (_64stub_input.f = v) : (_32stub_input.f = v))
#define _CsegHdr_(m) ((_dynPhdr_( p_type ) == PT_LOAD) && ( ( _dynPhdr_( p_flags ) & (m) ) == (m) ))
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
				_dynSIn_(c_start, _dynPhdr_(p_vaddr));
				_dynSIn_(c_size, _dynPhdr_(p_memsz));
				//_dynSIn_(c_size, 0x10);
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
			//_dynPhdrS_(p_flags, (PF_X|PF_R|PF_W));
		}
		if ((counter & 0xffff) == 0xf || !code_found) {
			fprintf(stderr, "Could Not Work with this Elf!\n");
			cleanup_lv13(data);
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
