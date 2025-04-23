.PHONY: all clean deepclean format includes tidy zip

.PRECIOUS: tests/%
.SECONDARY: build/%.o

CC = gcc
CFLAGS = -g -Wall -std=gnu11 -O2
VFLAGS = --leak-check=full --show-leak-kinds=definite

HEADERS = $(filter-out src/headers/log.h, $(wildcard src/headers/*.h))
CODE = $(filter-out src/log.c, $(wildcard src/*.c))
SOURCES = $(CODE) $(HEADERS)

## SYS
CLIENT = sys/client/
DATA = sys/data/
ROUTAGE = sys/routage/
TEST = sys/tests/
BUILD = sys/build/
CLIENT_EXEC = ./sys/tests/client
ROUTAGE_EXEC = ./sys/tests/routage
DATA_EXEC = ./sys/tests/
LINKER_OBJS = $(BUILD)routage.o $(BUILD)pipe.o $(BUILD)message.o
LINKER_C = src/pipe.c src/message.c src/log.c

## TOP LEVEL RULES
pipe: pipe.test
message : message.test

routage : routage_test
client : client_test
data : data_test

## SYS comp

Pipe_file_init : deepclean_Pipe
	mkdir Pipe_file
	mkdir Pipe_file/Server
	mkdir Pipe_file/Server/In
	mkdir Pipe_file/Server/Out
	mkdir Pipe_file/Client
	mkdir Pipe_file/Client/In
	mkdir Pipe_file/Client/Out

routage_fifo_sim : Pipe_file_init
	mkfifo Pipe_file/Client/In/client_0
	mkfifo Pipe_file/Client/In/client_1
	mkfifo Pipe_file/Client/Out/client_0
	mkfifo Pipe_file/Client/Out/client_1

routage_build :
	@mkdir -p sys/build
	$(CC) $(CFLAGS) -c $(ROUTAGE)routage.c -o $(BUILD)routage.o

routage_test_sim : routage_build routage_fifo_sim
	@mkdir -p sys/tests
	$(CC) $(CFLAGS) -o $(TEST)routage $(ROUTAGE)routage.c $(LINKER_C)
	$(ROUTAGE_EXEC) &

routage_test_no_sim : routage_build
	@mkdir -p sys/tests
	$(CC) $(CFLAGS) -o $(TEST)routage $(ROUTAGE)routage.c $(LINKER_C)

client_build :
	@mkdir -p sys/build
	$(CC) $(CFLAGS) -c $(CLIENT)client.c -o $(BUILD)client.o

client_test : client_build
	@mkdir -p sys/tests
	$(CC) $(CFLAGS) -o $(TEST)client $(CLIENT)client.c $(LINKER_C)

data_build :
	@mkdir -p sys/build
	$(CC) $(CFLAGS) -c $(DATA)data.c -o $(BUILD)Database_9012.o &

data_test : data_build
	@mkdir -p sys/tests
	$(CC) $(CFLAGS) -o $(TEST)Database_9012 $(DATA)data.c $(LINKER_C)


test_systeme_without_client: deepclean routage_fifo_sim data_test routage_test_no_sim
	@echo "Lancement des serveurs dans des terminaux séparés..."

	gnome-terminal -- bash -c "$(DATA_EXEC)Database_9012  "Pipe_file/Server/Out/Database_9012" "Pipe_file/Server/In/Database_9012" "sys/data/Lieux.txt" "sys/data/Menus.txt"; exec bash"
	gnome-terminal -- bash -c "$(ROUTAGE_EXEC) ; exec bash"

	sleep 2
	@echo " "
	@echo "------------------TEST------------------"
	@echo "|D|9012|5678|9012||" > Pipe_file/Client/Out/client_0
	@cat Pipe_file/Client/In/client_0


## pipe // message
clean:
	@rm -f build/*.o
	@rm -f tests/*
	@rm -f Pipe_file/Client/In/*
	@rm -f Pipe_file/Client/Out/*
	@rm -f Pipe_file/Server/In/*
	@rm -f Pipe_file/Server/Out/*
	@rm -f sys/tests/*
	@rm -f sys/build/*.o

deepclean_Pipe :
	@rm -rf Pipe_file

deepclean: clean
	@rm -rf build
	@rm -rf tests
	@rm -rf sys/build
	@rm -rf sys/tests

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