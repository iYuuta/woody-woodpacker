#include "../includes/woody.h"

void elf_parser(t_woody *w) {
    w->elf.ehdr = (Elf64_Ehdr *)w->in.buff;
    unsigned char *phdr_table = w->in.buff + w->elf.ehdr->e_phoff; // offset of the start of the entries
    int i = 0;
    while (i < w->elf.ehdr->e_phnum) {
        Elf64_Phdr *entry = (Elf64_Phdr *)(phdr_table + i * w->elf.ehdr->e_phentsize);
        if (entry->p_type == PT_LOAD && (entry->p_flags & PF_X))
            w->elf.text_phdr = entry;
        if (entry->p_type == PT_GNU_STACK)
            w->elf.stub_phdr = entry;
        i++;
    }
    if (w->elf.text_phdr == NULL || w->elf.stub_phdr == NULL)
    {
        write(2, "Error\n", 6);
        exit(1);
    }
    w->elf.text_offset = w->elf.text_phdr->p_offset;
    w->elf.text_size = w->elf.text_phdr->p_filesz;
}