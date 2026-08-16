#ifndef WOODY_H
# define WOODY_H

# include <elf.h>
# include <fcntl.h>
# include <stdbool.h>
# include <stdio.h>
# include <stdlib.h>
# include <unistd.h>

typedef struct s_file
{
    char        *path;
    unsigned char *buff;
    size_t      size;
}   t_file;

typedef struct s_key {
    unsigned char   bytes[8];
    bool            provided;
} t_key;

typedef struct s_elf
{
    Elf64_Ehdr  *ehdr;
    Elf64_Phdr  *text_phdr;
    Elf64_Phdr  *stub_phdr;
    size_t      text_offset;
    size_t      text_size;
}   t_elf;

typedef struct s_stub
{
    unsigned char   *bytes;
    size_t          size;
}   t_stub;

typedef struct s_woody
{
    t_file  in;
    t_elf   elf;
    t_key   key;
    t_stub  stub;
}   t_woody;

void parse_args(int ac, char **av, t_woody *w);
void read_file(t_woody *w);
void write_file(t_woody *w);
void elf_parser(t_woody *w);
void load_stub(t_woody *w);
void append_stub(t_woody *w);

#endif