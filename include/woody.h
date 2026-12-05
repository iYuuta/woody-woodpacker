#ifndef WOODY_WOODPACKER 
#define WOODY_WOODPACKER

#define _GNU_SOURCE

#include <elf.h>

#include <sys/mman.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <time.h>

// GENERAL PURPOSE MACROS
#define PNAME              "woody_woodpacker"
#define woody_version      "0x1 <foundations.>"
#define TPNAME             "woody"
#define value_params_size   0x3

// FILE SIGNATURES
#define ELF_MAGIC          "\x7f\x45\x4c\x46"
#define PE_MAGIC           "\x50\x45\x00\x00"
#define MACH_O_MAGIC       "\xfe\xed\xfa\xce"

// XTEA
#define XTEA_ROUNDS        0x40
#define XTEA_DELTA         0x9e3779b9

// KBYTES UNITS IN BYTES
#define _64KB              0x10000
#define _32KB              0x8000
#define _16KB              0x4000
#define _08KB              0x2000
#define _04KB              0x1000

// UNSINGED INTEGER TYPES MAX VALUES
#define U64_MAX            0xffffffffffffffff
#define U32_MAX            0xffffffff
#define U16_MAX            0xffff
#define U08_MAX            0xff

#define _likely_(x)        __builtin_expect(!!(x), 1)
#define _unlikely_(x)      __builtin_expect(!!(x), 0)

typedef enum {
	ELF,
	PE,
	MACH_O
} FT;

typedef enum {
	_32,
	_64
} ARCH;

#define DEFAULT_FT          ELF
#define DEFAULT_ARCH        _32

typedef struct {
	uint8_t		version: 1;
	uint8_t		help: 1;
	uint8_t		verbose: 1;
	bool		isset_arch: 1;
	bool		isset_type: 1;
	bool		isset_verbose: 1;
	bool		isset_key: 1;
	size_t		file_size;
	uint32_t	key[4];
	ARCH		arch;  // 32, 64
	FT		etype; // elf, pe, mach-o
} __attribute__((packed)) _options;

typedef struct {
	size_t		file_size;
} __attribute__((packed)) _output;

typedef struct {
	int		_sfile;
	uint8_t		*_smemptr;
	size_t		file_size;
} __attribute__((packed)) _stub;

typedef struct {
	int32_t		c_foff;
	int32_t		s_vaddr; // -32
	int32_t		p_entry; // -28
	int32_t		c_start; // -24
	uint32_t	c_size;  // -20
	uint32_t	key[4];  // -16
} __attribute__((packed)) _32stub_in;

typedef struct {
	int64_t		c_foff;
	int64_t		p_entry; // -48
	int64_t		s_vaddr; // -40
	int64_t		c_start; // -32
	uint64_t	c_size;  // -24
	uint32_t	key[4];  // -16
} __attribute__((packed)) _64stub_in;

typedef struct {
	int		_ifile;
	int		_ofile;
	uint8_t		*_imemptr;
	uint8_t		*_omemptr;
	_output		output;
	_options	input;
	_stub		stub;
} __attribute__((packed)) _data;

// ass_src/xtea_encipher_64.asm
extern void encipher64(uint32_t*, uint32_t*);

// ass_src/ft_unlink64.asm
extern void ft_unlink(uint8_t *);

// utils.c
size_t round_up_page_size(size_t);
size_t round_up_64(size_t);

// file_io.c
void elf_outfile(_data*);
void elf_stub_prepare(_data*);

// ENio.c
uint16_t rd16(uint8_t*, bool);
uint32_t rd32(uint8_t*, bool);
uint64_t rd64(uint8_t*, bool);

// cleanup.c
void cleanup_lv0(_data*);
void cleanup_lv1(_data*);
void cleanup_lv2(_data*);
void cleanup_lv3(_data*);
void cleanup_lv01(_data*);
void cleanup_lv23(_data*);
void cleanup_lv13(_data*);
void cleanup_lv12(_data*);

// string.c
void wmemzero(volatile uint8_t*, uint32_t); 
void wmemset(volatile void*, uint8_t, uint32_t);
void wmemsetw(volatile uint16_t*, uint16_t, uint32_t);
void wmemsetdw(volatile uint32_t*, uint32_t, uint32_t);
uint8_t wmemcmp(uint8_t*, uint8_t*, uint64_t);
uint8_t wstrcmp(uint8_t*, uint8_t*);
void wmemcpy(void*, void*, uint64_t);
void wstrcpy(uint8_t*, uint8_t*);
uint16_t wstrlen(uint8_t*);

// xtea.c
void encipher(uint32_t[], uint32_t[]);
void decipher(uint32_t[], uint32_t[]);

// print.c
void print_usage(uint64_t);
void display_help();

// parse.c
bool parse_params(uint64_t, char **, _data*);

// elf.c, pe.c, macho.c
int elf_pack_main(_data*);
int pe_pack_main(_data*);
int macho_pack_main(_data*);

#endif
