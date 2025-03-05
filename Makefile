CC = clang
GCC = gcc
IN = src/
OUT = Build/Objects/
CFLAGS = -g -Wall

all : object/%.o

object/%.o : src/%.c src/%.h
	@mkdir -p objects
	$(CC) $(CFLAGS) -c $< -o $@

build :
	$(GCC) $(FLAGS) $(IN)main.c -o $(OUT)main.o

test : build
	./$(OUT)main.o

clean :
	rm $(OUT)/main.o
