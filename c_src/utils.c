#include <woody.h>

size_t round_up_page_size(size_t addr) {

        if (addr % 4096 == 0)
                return addr;
        return addr + (4096 - (addr % 4096));
}

size_t round_up_64(size_t v) {

        if (v % 64 == 0)
                return v;
        return v + (64 - (v % 64));
}

