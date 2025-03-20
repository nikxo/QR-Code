.PHONY: all clean deepclean format includes tidy zip

.PRECIOUS: tests/%
.SECONDARY: build/%.o

CC = gcc
CFLAGS = -g -Wall -std=gnu11 -O2
VFLAGS = --leak-check=full --show-leak-kinds=definite

HEADERS = $(filter-out src/headers/log.h, $(wildcard src/headers/*.h))
CODE = $(filter-out src/log.c, $(wildcard src/*.c))
SOURCES = $(CODE) $(HEADERS)

## TOP LEVEL RULES
all: pipe.test

message : message.test

clean:
	@rm -f build/*.o
	@rm -f Pipe_file/*.fifo

deepclean: clean
	@rm -rf build
	@rm -rf tests

format: $(SOURCES)
	clang-format -i $^

includes: $(SOURCES)
	include-what-you-use $(CFLAGS) $^

tidy: $(SOURCES)
	clang-tidy $^

zip: deepclean
	@[ -e nom_du_fichier ] && rm nom_du_fichier || true
	@cd .. && zip -r named_pipe.zip named_pipe

## Generics
tests/%: src/%.c build/log.o
	@mkdir -p tests
	$(CC) -D TEST $(CFLAGS) -o $@ $^

build/%.o: src/%.c src/headers/%.h
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

FORCE:
%.test: tests/%
	@clear
	$^

FORCE:
%.valgrind: tests/%
	@clear
	valgrind $(VFLAGS) $^