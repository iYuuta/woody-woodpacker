CC = gcc 
SRC = $(wildcard src/*.c)
HR = $(wildcard include/*.h)
OBJ = $(patsubst src/%.c, build/%.o, $(SRC))
NAME = woody_woodpacker

all: $(NAME)

$(NAME): $(OBJ)
	$(CC) -o $(NAME) $(OBJ)

build/%.o: src/%.c $(HR)
	@mkdir -p $(dir $@)
	$(CC) -std=c11 -Iinclude -c $< -o $@ 

clean:
	rm -rf build

fclean: clean
	rm -rf $(NAME) woody

re: fclean all

.PHONY: clean
