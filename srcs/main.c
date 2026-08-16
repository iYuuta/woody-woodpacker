#include "../includes/woody.h"

int main(int ac, char **av) {
    if (ac != 2) {
        write(2, "Error\n", 6);
        return 1;
    }
    t_woody woody;
    parse_args(ac, av, &woody);
    read_file(&woody);
    elf_parser(&woody);
    load_stub(&woody);
    append_stub(&woody);
    write_file(&woody);
}