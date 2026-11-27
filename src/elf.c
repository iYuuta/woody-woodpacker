#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <woody.h>

void elf_outfile(_data *data) {
	data->_ofile = open(TPNAME, O_RDWR | O_CREAT | O_TRUNC, 0700);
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

void *tmp_elf_outfile(_data *data, size_t size) {
	void *ptr = NULL;
	int fd = open("woody", O_RDWR | O_CREAT | O_TRUNC, 0700);
	if (_unlikely_(fd < 0)) {
		perror("open");
		cleanup_lv1(data);
		exit(1);
	}

	size = lseek(fd, size - 1, SEEK_SET);
	if (_unlikely_(size < 0)) {
		perror("lseek");
		cleanup_lv2(data);
		exit(1);
	}

	write(fd, "", 1);

	ptr = mmap(NULL, size, PROT_WRITE, MAP_SHARED, fd, 0);
	if (ptr == MAP_FAILED) {
		perror("mmap");
		cleanup_lv12(data);
		exit(1);
	}
	close(fd);
	return ptr;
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

void *load_stub(const char *path, size_t *size) {
	int fd;
    void *ptr;
	off_t length;

	fd = open(path, O_RDONLY);
    if (fd == -1) {
		fprintf(stderr, "Stub code doesn't exist. Fuck off!\n");
        return NULL;
    }
	length = lseek(fd, 0, SEEK_END);
	if (length <= 0) {
		fprintf(stderr, "just Fuck off!\n");
		close(fd);
		return NULL;
	}
	ptr = mmap(NULL, (size_t)length, PROT_READ | PROT_WRITE, MAP_PRIVATE, fd, 0);
	close(fd);
	if (ptr == MAP_FAILED) {
		fprintf(stderr, "mmap failed. Fuck off!\n");
        return NULL;
	}
	*size = (size_t)length;
    return ptr;
}

size_t round_up_page_size(size_t addr) {

    if (addr % 4096 == 0)
        return addr;
    return addr + (4096 - (addr % 4096));
}

void elf_inject(_data *data, uint16_t ph_entry, size_t highest_address) {
    Elf64_Ehdr *_64Ehdr = (Elf64_Ehdr*)data->_imemptr;
    Elf32_Ehdr *_32Ehdr = (Elf32_Ehdr*)data->_imemptr;

    #define _dynEhdr_(f) (_likely_(data->input.arch == _64) ? _64Ehdr->f : _32Ehdr->f)

    bool is_64 = (data->input.arch == _64);
    uint64_t e_entry = _dynEhdr_(e_entry);
    size_t size = 0;
    void *ptr = load_stub(is_64 ? "./asm/stub_64.bin" : "./asm/stub_32.bin", &size);
    if (ptr == NULL) {
        cleanup_lv1(data);
        exit(1);
    }

    size_t stub_vaddr = round_up_page_size(highest_address) + (data->input.file_size % 4096);

    if (!is_64 && stub_vaddr > UINT32_MAX) {
        fprintf(stderr, "stub_vaddr overflows 32-bit address space. Fuck off!\n\n");
        munmap(ptr, size);
        cleanup_lv1(data);
        exit(1);
    }
	void *outfile = tmp_elf_outfile(data, data->input.file_size + size);
    wmemcpy((unsigned char *)outfile, (unsigned char *)data->_imemptr, data->input.file_size); // temp copy of the original elf file before the encryption

    if (is_64) {
        int64_t entry_delta = (int64_t)_64Ehdr->e_entry - (int64_t)stub_vaddr;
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
        int32_t entry_delta = (int32_t)_32Ehdr->e_entry - (int32_t)stub_vaddr;
        wmemcpy((unsigned char *)(ptr) + (size - 4), (unsigned char *)&entry_delta, 4);

        Elf32_Phdr *_32Phdr_stub = (Elf32_Phdr*)(outfile + _32Ehdr->e_phoff + ph_entry*_32Ehdr->e_phentsize);
        _32Phdr_stub->p_type = PT_LOAD;
        _32Phdr_stub->p_offset = data->input.file_size;
        _32Phdr_stub->p_flags = PF_R | PF_X;
        _32Phdr_stub->p_vaddr = (Elf32_Addr)stub_vaddr;
        _32Phdr_stub->p_paddr = (Elf32_Addr)stub_vaddr;
        _32Phdr_stub->p_align = 0x1000;
        _32Phdr_stub->p_filesz = (Elf32_Word)size;
        _32Phdr_stub->p_memsz = (Elf32_Word)size;
        Elf32_Ehdr *elf_header = (Elf32_Ehdr *)outfile;
        elf_header->e_entry = (Elf32_Addr)stub_vaddr;
    }

    wmemcpy((unsigned char *)(outfile) + data->input.file_size, (unsigned char *)ptr, size);
    if (munmap(ptr, size) != 0) {
        fprintf(stderr, "munmap failed. Fuck off!\n");
        cleanup_lv1(data);
        exit(1);
    }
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
		size_t highest_address = 0;
		for (uint16_t c_ph=0; c_ph < e_phnum && c_ph < U16_MAX; c_ph++) {
			_64Phdr = (Elf64_Phdr*)(data->_imemptr + e_phoff + c_ph*e_phentsize);
			_32Phdr = (Elf32_Phdr*)(data->_imemptr + e_phoff + c_ph*e_phentsize);
			if (_dynPhdr_(p_type) == PT_LOAD) {
				size_t seg_end = (size_t)_dynPhdr_(p_vaddr) + (size_t)_dynPhdr_(p_memsz);
				if (highest_address < seg_end)
					highest_address = seg_end;
			}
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
		elf_inject(data, counter >> 0x10, highest_address);
	}

	cleanup_lv13(data);
	return 0;
}
