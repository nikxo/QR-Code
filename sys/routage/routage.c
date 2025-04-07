//
// Created by nico on 24/03/25.
//
#include <stddef.h> // for NULL
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include "routage.h"
#include "../../src/headers/message.h"
#include "../../src/headers/pipe.h"
#include "../../src/headers/log.h"

#define MESSAGE_SIZE 1024
#define HANDLER_NB 4
#define FICHIER_FILE_SIZE 120



typedef struct RoutingEntry {
    unsigned server;
    unsigned site;
    unsigned menu;
    char *client_pipe_name_in;
    char *client_pipe_name_out;
    struct RoutingEntry *next;
} RoutingEntry;

RoutingEntry *routing_table = NULL;

void routing_add(unsigned server, unsigned site, unsigned menu, const char *client_pipe_in) {
    RoutingEntry *entry = malloc(sizeof(RoutingEntry));
    entry->server = server;
    entry->site = site;
    entry->menu = menu;
    entry->client_pipe_name_in = strdup(client_pipe_in);
    entry->next = routing_table;
    routing_table = entry;
}

RoutingEntry *routing_find(unsigned server, unsigned site, unsigned menu) {
    RoutingEntry *current = routing_table;
    while (current != NULL) {
        if (current->server == server &&
            current->site == site &&
            current->menu == menu) {
            return current;
            }
        current = current->next;
    }
    return NULL;
}

void routing_remove(unsigned server, unsigned site, unsigned menu) {
    RoutingEntry **indirect = &routing_table;
    while (*indirect != NULL) {
        RoutingEntry *entry = *indirect;
        if (entry->server == server &&
            entry->site == site &&
            entry->menu == menu) {
            *indirect = entry->next;
            free(entry->client_pipe_name_in);
            free(entry);
            return;
            }
        indirect = &entry->next;
    }
}

char* multi_pipe_read_client() {
    static char pipe_tab[HANDLER_NB][FICHIER_FILE_SIZE];
    static char result[250];

    for (int i = 0; i < HANDLER_NB; i++) {
        char buffer_name_in[120];
        sprintf(buffer_name_in, "Pipe_file/Read_From_Routage/client_%d.fifo", i);

        if (access(buffer_name_in, F_OK) == 0) {
            printf("Le fichier %s existe. (multi_pipe_read_client)\n", buffer_name_in);
            strcpy(pipe_tab[i], buffer_name_in);
        } else {
            pipe_tab[i][0] = '\0';
        }
    }

    result[0] = '\0';
    for (int i = 0; i < HANDLER_NB; i++) {
        if (pipe_tab[i][0] != '\0') {
            strcat(result, pipe_tab[i]);
            strcat(result, "\n");
        }
    }

    return result;
}

int result_into_array(char* input, char output[HANDLER_NB][FICHIER_FILE_SIZE]) {
    int count = 0;
    char *token = strtok(input, "\n");

    while (token != NULL && count < HANDLER_NB) {
        strncpy(output[count], token, FICHIER_FILE_SIZE);
        output[count][FICHIER_FILE_SIZE - 1] = '\0';
        count++;
        token = strtok(NULL, "\n");
    }

    for (int i = count; i < HANDLER_NB; i++) {
        output[i][0] = '\0';
    }

    return count;
}

void init_multi_pipe(Pipe **pipes,char fichiers[HANDLER_NB][FICHIER_FILE_SIZE], int nb_fichiers) {
    for (int i = 0; i < nb_fichiers; i++) {
        if (pipes[i] == NULL) {
            char client_pipe_name_out[FICHIER_FILE_SIZE];
            sprintf(client_pipe_name_out, "Pipe_file/Write_From_Routage/client_%d.fifo", i);
            pipes[i] = pipe_new(fichiers[i],client_pipe_name_out);
            printf("Pipe %s init.\n", client_pipe_name_out);
        }
    }
}

int main(int argc, char *argv[]) {
    Pipe **pipes = malloc(HANDLER_NB * sizeof(Pipe*));

    while (1) {
        char fichiers_tab[HANDLER_NB][FICHIER_FILE_SIZE];
        char *rs = multi_pipe_read_client();
        int nb_fichiers = result_into_array(rs, fichiers_tab);

        printf("Nombre de fichiers trouvés : %d\n", nb_fichiers);

        for (int i = 0; i < nb_fichiers; i++) {
            printf("Fichier %d : %s\n", i, fichiers_tab[i]);
        }
        init_multi_pipe(pipes,fichiers_tab,nb_fichiers);


        char message_from_client[MESSAGE_SIZE];

        for (int i = 0; i < nb_fichiers ; i++) {
            int read_rt = pipe_read(pipes[i], message_from_client, MESSAGE_SIZE);
            if (read_rt > 0) {
                message msg;
                if (message_from_string(&msg, message_from_client) == 0) {
                    routing_add(msg.server, msg.site, msg.menu, pipes[i]->name_out_pipe);

                    RoutingEntry *rt = routing_find(msg.server, msg.site, msg.menu);
                    if (rt) {
                        log_info("Serveur: %u", rt->server);
                        log_info("Site: %u", rt->site);
                        log_info("Menu: %u", rt->menu);
                        pipe_write(pipes[i], message_from_client);
                    }else {
                        log_error("No entry table");
                    }
                } else {
                    log_error("Message invalide : %s", message_from_client);
                }
                message_free(&msg);
            }
        }

        for (int i = 0; i < nb_fichiers; i++) {
            pipe_free(pipes[i]);
        }


        RoutingEntry *current = routing_table;
        while (current != NULL) {
            RoutingEntry *next = current->next;
            free(current->client_pipe_name_in);
            free(current);
            current = next;
        }

    }


    return 0;
}
