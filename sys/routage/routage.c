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
#define ROUTAGE_PIPE_CLIENT "Pipe_file/client.fifo"
#define ROUTAGE_PIPE_DATA "Pipe_file/data.fifo"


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

int main(int argc, char *argv[]) {
    Pipe *pipe_from_client = pipe_new(ROUTAGE_PIPE_CLIENT, ROUTAGE_PIPE_DATA);  // lecture client
    Pipe *pipe_from_data   = pipe_new(ROUTAGE_PIPE_DATA, ROUTAGE_PIPE_CLIENT);  // lecture serveur


    char message_from_client[MESSAGE_SIZE];

    for (int i = 0; i < 4; i++) {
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

    return 0;
}
