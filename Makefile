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
test_system: deepclean data_test routage_test client_test launch_system

	@echo "------------Test Client Simple------------"
	sleep 2
	$(CLIENT_EXEC) '|9012|1234|1234'

	@echo "------------Test Client Simultaneous (same request -> Menu introuvable)------------"
	sleep 2
	$(CLIENT_EXEC) '|9012|1234|1234'
	$(CLIENT_EXEC) '|9012|1234|1234'
	$(CLIENT_EXEC) '|9012|1234|1234'

	@echo "------------Test Client Simultaneous (different request -> ALL correct)------------"
	sleep 2
	$(CLIENT_EXEC) '|9012|9012|1111'
	$(CLIENT_EXEC) '|1234|1234|4444'
	$(CLIENT_EXEC) '|5678|5678|5678'

	@echo "------------Test Client Manual Simultaneous (different request -> ALL correct)------------"
	sleep 2
	gnome-terminal -- bash -c "$(CLIENT_EXEC) ; exec bash"
	gnome-terminal -- bash -c "$(CLIENT_EXEC) ; exec bash"
	gnome-terminal -- bash -c "$(CLIENT_EXEC) ; exec bash"
	gnome-terminal -- bash -c "$(CLIENT_EXEC) ; exec bash"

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

routage_sim_manual : Pipe_file_init
	mkfifo Pipe_file/Client/In/client_0
	mkfifo Pipe_file/Client/In/client_1
	mkfifo Pipe_file/Client/Out/client_0
	mkfifo Pipe_file/Client/Out/client_1

routage_build :
	@mkdir -p sys/build
	$(CC) $(CFLAGS) -c $(ROUTAGE)routage.c -o $(BUILD)routage.o

routage_test_sim : routage_build routage_sim_manual
	@mkdir -p sys/tests
	$(CC) $(CFLAGS) -o $(TEST)routage $(ROUTAGE)routage.c $(LINKER_C)
	$(ROUTAGE_EXEC) &

routage_test : routage_build
	@mkdir -p sys/tests
	$(CC) $(CFLAGS) -o $(TEST)routage $(ROUTAGE)routage.c $(LINKER_C)

client_build :
	@mkdir -p sys/build
	$(CC) $(CFLAGS) -c $(CLIENT)client.c -o $(BUILD)client.o

client_test : client_build
	@mkdir -p sys/tests
	$(CC) $(CFLAGS) -o $(TEST)client $(CLIENT)client.c $(LINKER_C)

client_test_sim : client_test
	$(CLIENT_EXEC)

data_build :
	@mkdir -p sys/build
	$(CC) $(CFLAGS) -c $(DATA)data.c -o $(BUILD)Database_9012.o &

data_test : data_build
	@mkdir -p sys/tests
	$(CC) $(CFLAGS) -o $(TEST)Database_9012 $(DATA)data.c $(LINKER_C)
	$(CC) $(CFLAGS) -o $(TEST)Serveur_A_1234 $(DATA)data.c $(LINKER_C)
	$(CC) $(CFLAGS) -o $(TEST)Server_42_5678 $(DATA)data.c $(LINKER_C)

launch_system : deepclean data_test routage_test client_test
	gnome-terminal -- bash -c "$(DATA_EXEC)Database_9012  "Pipe_file/Server/Out/Database_9012" "Pipe_file/Server/In/Database_9012" "sys/data/Lieux.txt" "sys/data/Menus.txt"; exec bash"
	gnome-terminal -- bash -c "$(DATA_EXEC)Serveur_A_1234  "Pipe_file/Server/Out/Serveur_A_1234" "Pipe_file/Server/In/Serveur_A_1234" "sys/data/Lieux.txt" "sys/data/Menus.txt"; exec bash"
	gnome-terminal -- bash -c "$(DATA_EXEC)Server_42_5678  "Pipe_file/Server/Out/Server_42_5678" "Pipe_file/Server/In/Server_42_5678" "sys/data/Lieux.txt" "sys/data/Menus.txt"; exec bash"
	gnome-terminal -- bash -c "$(ROUTAGE_EXEC) ; exec bash"

launch_4_client : launch_system
	@echo "------------Test Client Manual Simultaneous (different request -> ALL correct)------------"
	sleep 2
	gnome-terminal -- bash -c "$(CLIENT_EXEC) ; exec bash"
	gnome-terminal -- bash -c "$(CLIENT_EXEC) ; exec bash"
	gnome-terminal -- bash -c "$(CLIENT_EXEC) ; exec bash"
	gnome-terminal -- bash -c "$(CLIENT_EXEC) ; exec bash"

launch_client_solo : deepclean data_test routage_test client_test
	gnome-terminal -- bash -c "$(DATA_EXEC)Database_9012  "Pipe_file/Server/Out/Database_9012" "Pipe_file/Server/In/Database_9012" "sys/data/Lieux.txt" "sys/data/Menus.txt"; exec bash"
	gnome-terminal -- bash -c "$(DATA_EXEC)Serveur_A_1234  "Pipe_file/Server/Out/Serveur_A_1234" "Pipe_file/Server/In/Serveur_A_1234" "sys/data/Lieux.txt" "sys/data/Menus.txt"; exec bash"
	gnome-terminal -- bash -c "$(DATA_EXEC)Server_42_5678  "Pipe_file/Server/Out/Server_42_5678" "Pipe_file/Server/In/Server_42_5678" "sys/data/Lieux.txt" "sys/data/Menus.txt"; exec bash"
	gnome-terminal -- bash -c "valgrind $(ROUTAGE_EXEC) ; exec bash"
	@echo "------------Test Client Manual Simultaneous (different request -> ALL correct)------------"
	sleep 2
	gnome-terminal -- bash -c "$(CLIENT_EXEC) ; exec bash"

valgrind_system : deepclean data_test routage_test client_test
	gnome-terminal -- bash -c "valgrind --log-file=logs/Database_9012.valgrind.txt $(DATA_EXEC)Database_9012  "Pipe_file/Server/Out/Database_9012" "Pipe_file/Server/In/Database_9012" "sys/data/Lieux.txt" "sys/data/Menus.txt"; exec bash"
	gnome-terminal -- bash -c "valgrind --log-file=logs/Serveur_A_1234.valgrind.txt $(DATA_EXEC)Serveur_A_1234  "Pipe_file/Server/Out/Serveur_A_1234" "Pipe_file/Server/In/Serveur_A_1234" "sys/data/Lieux.txt" "sys/data/Menus.txt"; exec bash"
	gnome-terminal -- bash -c "valgrind --log-file=logs/Server_42_5678.valgrind.txt  $(DATA_EXEC)Server_42_5678  "Pipe_file/Server/Out/Server_42_5678" "Pipe_file/Server/In/Server_42_5678" "sys/data/Lieux.txt" "sys/data/Menus.txt"; exec bash"
	gnome-terminal -- bash -c "valgrind --log-file=logs/Routage.valgrind.txt $(ROUTAGE_EXEC) ; exec bash"
	@echo "------------Test Client Manual Simultaneous (different request -> ALL correct)------------"
	sleep 2
	gnome-terminal -- bash -c "$(CLIENT_EXEC) ; exec bash"
	gnome-terminal -- bash -c "$(CLIENT_EXEC) ; exec bash"
	gnome-terminal -- bash -c "$(CLIENT_EXEC) ; exec bash"
	gnome-terminal -- bash -c "$(CLIENT_EXEC) ; exec bash"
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