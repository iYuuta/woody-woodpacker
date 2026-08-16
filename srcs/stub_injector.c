#include "../includes/woody.h"

void	*ft_memcpy(void *dst, const void *src, size_t n)
{
	size_t		i;
	const char	*s1;
	char		*s2;

	i = 0;
	s1 = (const char *)src;
	s2 = (char *)dst;
	if (s1 == s2)
		return (dst);
	while (i < n)
	{
		s2[i] = s1[i];
		i++;
	}
	return (dst);
}

void load_stub(t_woody *w) {
    char path[] = "./stub/stub.bin";
    int fd;
    off_t size;

    fd = open(path, O_RDONLY);
    if (fd < 0) {
        write(2, "Error\n", 6);
        free(w->in.buff);
        exit(1);
    }
    size = lseek(fd, 0, SEEK_END);
    if (size < 0) {
        write(2, "Error\n", 6);
        free(w->in.buff);
        exit(1);
    }
    w->stub.bytes = malloc(size);
    if (w->stub.bytes == NULL) {
        write(2, "Error\n", 6);
        free(w->in.buff);
        exit(1);
    }
    w->stub.size = size;
    lseek(fd, 0, SEEK_SET);
    ssize_t bytes_read = read(fd, w->stub.bytes, size);
    if (bytes_read != size) {
        write(2, "Error\n", 6);
        free(w->in.buff);
        exit(1);
    }
    close(fd);
}

size_t round_up_page_size(size_t addr) {

    if (addr % 4096 == 0)
        return addr;
    return addr + (4096 - (addr % 4096));
}

size_t find_free_vaddr(t_woody *w) {
    unsigned char *phdr_table = w->in.buff + w->elf.ehdr->e_phoff;
    int i = 0;
    size_t highest_addr = 0;

    while (i < w->elf.ehdr->e_phnum) {
        Elf64_Phdr *entry = (Elf64_Phdr *)(phdr_table + i * w->elf.ehdr->e_phentsize);
        if (entry->p_type == PT_LOAD) {
            if (entry->p_vaddr + entry->p_memsz > highest_addr)
                highest_addr = entry->p_vaddr + entry->p_memsz;
        }
        i++;
    }
    return round_up_page_size(highest_addr);
}

void build_stub_segment(t_woody *w) {
    size_t vaddr = find_free_vaddr(w);
    size_t stub_off = w->in.size - w->stub.size;

    w->elf.ehdr->e_entry = vaddr;
    w->elf.stub_phdr->p_align = 0x1000;
    w->elf.stub_phdr->p_filesz = w->stub.size;
    w->elf.stub_phdr->p_flags = PF_R | PF_X;
    w->elf.stub_phdr->p_memsz = w->stub.size;
    w->elf.stub_phdr->p_offset = stub_off;
    w->elf.stub_phdr->p_paddr = vaddr;
    w->elf.stub_phdr->p_type = PT_LOAD;
    w->elf.stub_phdr->p_vaddr = vaddr;
}

void append_stub(t_woody *w) {
    size_t padded_offset_size;
    unsigned char *new_buff;

    padded_offset_size = round_up_page_size(w->in.size);
    new_buff = malloc(padded_offset_size + w->stub.size);
    if (new_buff == NULL) {
        write(2, "Error\n", 6);
        free(w->in.buff);
        free(w->stub.bytes);
        exit(1);
    }
    ft_memcpy(new_buff, w->in.buff, w->in.size);
    int i = w->in.size;
    while (i < padded_offset_size) {
        new_buff[i] = 0;
        i++;
    }
    ft_memcpy(new_buff + padded_offset_size, w->stub.bytes, w->stub.size);
    w->in.size = padded_offset_size + w->stub.size;
    free(w->in.buff);
    w->in.buff = new_buff;
    elf_parser(w);
    build_stub_segment(w);
}