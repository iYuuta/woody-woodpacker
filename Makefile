NAME      = woody_woodpacker
CC        = gcc
CFLAGS    = -Iinclude 
AS        = nasm
ASFLAGS   = -f elf64
LDFLAGS   =
ASBFLAGS  = -f bin 

C_SRCS        = $(wildcard c_src/*.c)
ASS_SRCS      = $(wildcard ass_src/*.asm)
ASS_STUB_SRCS = $(wildcard ass_src/*.s)
HEADERS       = $(wildcard include/*.h)

C_OBJS        = $(patsubst c_src/%.c, build/%.o, $(C_SRCS))
ASS_OBJS      = $(patsubst ass_src/%.asm, build/%.o, $(ASS_SRCS))
STUB_BINS     = $(patsubst ass_src/%.s, stubs_bin/%.bin, $(ASS_STUB_SRCS)) 
OBJS          = $(C_OBJS) $(ASS_OBJS)

all: $(NAME)

$(NAME): $(OBJS) $(STUB_BINS)
	$(CC) $(LDFLAGS) -g -fsanitize=address -o $(NAME) $(OBJS)

build/%.o: c_src/%.c $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@ 

build/%.o: ass_src/%.asm $(HEADERS)
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@ 

stubs_bin/%.bin: ass_src/%.s
	@mkdir -p $(dir $@)
	$(AS) $(ASBFLAGS) $< -o $@

clean:
	rm -rf build

fclean: clean
	rm -rf $(NAME) stubs_bin

re: fclean all

.PHONY: all clean fclean re
