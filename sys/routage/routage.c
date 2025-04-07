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
    static char pipe_tab[8][40];
    static char result[160];

    for (int i = 0; i < 8; i++) {
        char buffer_name_in[40];
        sprintf(buffer_name_in, "Pipe_file/client_%d.fifo", i+1);

        if (access(buffer_name_in, F_OK) == 0) {
            printf("Le fichier %s existe.\n", buffer_name_in);
            strcpy(pipe_tab[i], buffer_name_in);
        } else {
            pipe_tab[i][0] = '\0';
        }
    }

    result[0] = '\0';
    for (int i = 0; i < 8; i++) {
        if (pipe_tab[i][0] != '\0') {
            strcat(result, pipe_tab[i]);
            strcat(result, "\n");
        }
    }

    return result;
}

int result_into_array(char* input, char output[8][40]) {
    int count = 0;
    char *token = strtok(input, "\n");

    while (token != NULL && count < 8) {
        strncpy(output[count], token, 39);
        output[count][39] = '\0';
        count++;
        token = strtok(NULL, "\n");
    }

    for (int i = count; i < 8; i++) {
        output[i][0] = '\0';
    }

    return count;
}





int main(int argc, char *argv[]) {
    //Pipe *pipe_from_client = pipe_new(, ROUTAGE_PIPE_DATA_PATH);  // lecture client
    //Pipe *pipe_from_data   = pipe_new(ROUTAGE_PIPE_DATA_PATH, ROUTAGE_PIPE_CLIENT_PATH);  // lecture serveur

    while (1) {
        char fichiers_tab[4][40];
        char *rs = multi_pipe_read_client();
        int nb_fichiers = result_into_array(rs, fichiers_tab);

        printf("Nombre de fichiers trouvés : %d\n", nb_fichiers);

        for (int i = 0; i < nb_fichiers; i++) {
            printf("Fichier %d : %s\n", i+1, fichiers_tab[i]);
        }

        char message_from_client[MESSAGE_SIZE];

        for (int i = 0; nb_fichiers < 4; i++) {
            int read_rt = pipe_read(pipe_from_client, message_from_client, sizeof(message_from_client));
            if (read_rt > 0) {
                message msg;
                if (message_from_string(&msg, message_from_client) == 0) {
                    routing_add(msg.server, msg.site, msg.menu, "client.fifo");

                    RoutingEntry *rt = routing_find(msg.server, msg.site, msg.menu);
                    if (rt) {
                        log_info("Serveur: %u", rt->server);
                        log_info("Site: %u", rt->site);
                        log_info("Menu: %u", rt->menu);
                        pipe_write(pipe_from_client, message_from_client);
                    }else {
                        log_error("No entry table");
                    }
                } else {
                    log_error("Message invalide : %s", message_from_client);
                }
                message_free(&msg);
            }
        }

        pipe_free(pipe_from_client);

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
