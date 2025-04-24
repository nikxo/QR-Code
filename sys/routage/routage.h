//
// Created by nico on 24/03/25.
//
#define MESSAGE_SIZE 1024
#define HANDLER_NB 4
#define FICHIER_FILE_SIZE 140
#define HANDLER_SERVER 10
#define MAX_LINE 256
#define FIFO_NAME_MAX 128
#include <time.h>
#ifndef ROUTAGE_H
#define ROUTAGE_H

#include <stdio.h>
#include <sys/stat.h>  // Pour mkfifo
#include <errno.h>
#include "../../src/headers/message.h"
#include "../../src/headers/pipe.h"
#include "../../src/headers/log.h"
#include <stddef.h> // for NULL
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>


typedef struct {
    char file_path_in[FICHIER_FILE_SIZE];
    char file_path_out[FICHIER_FILE_SIZE];
    int id;
} ServerInfo;

typedef struct RoutingEntry {
    unsigned server;
    unsigned site;
    unsigned menu;
    char *client_pipe_name_in;
    struct RoutingEntry *next;
} RoutingEntry;

extern RoutingEntry *routing_table;


RoutingEntry *routing_table = NULL;

void routing_add(unsigned server, unsigned site, unsigned menu, const char *client_pipe_in) {
    RoutingEntry *entry = malloc(sizeof(RoutingEntry));
    entry->server = server;
    entry->site = site;
    entry->menu = menu;
    log_info("Adding route to server %u, %u, %u\n", entry->server, entry->site, entry->menu);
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
            log_info("Found message in Table %u, %u, %u\n", current->server, current->site, current->menu);
            return current;
            }
        current = current->next;
    }
    return NULL;
}

void routing_remove(unsigned server, unsigned site, unsigned menu, char *client_pipe_in) {
    log_info("<Server> Removed from routing table : %u %u %u %s",server,site,menu,client_pipe_in);
    RoutingEntry **indirect = &routing_table;
    while (*indirect != NULL) {
        RoutingEntry *entry = *indirect;
        if (entry->server == server &&
            entry->site == site &&
            entry->menu == menu && strcmp(client_pipe_in, entry->client_pipe_name_in) == 0) {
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
        sprintf(buffer_name_in, "Pipe_file/Client/In/client_%d", i);

        if (access(buffer_name_in, F_OK) == 0) {
            //printf("Le fichier %s existe. (multi_pipe_read_client)\n", buffer_name_in);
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
            sprintf(client_pipe_name_out, "Pipe_file/Client/Out/client_%d", i);
            pipes[i] = pipe_new(client_pipe_name_out,fichiers[i]);
            printf("Pipe init (In : %s Out: %s.\n", fichiers[i],client_pipe_name_out);
        }
    }
}

void init_server_pipe(Pipe **pipes,ServerInfo server[HANDLER_SERVER], const int nb) {
    for (int i = 0; i < nb; i++) {
        if (pipes[i] == NULL) {
            pipes[i] = pipe_new(server[i].file_path_in,server[i].file_path_out);
            printf("Pipe init (In : %s Out: %s. Id: %d.\n", server[i].file_path_in, server[i].file_path_out, server[i].id);
        }
    }
}



int create_fifos_from_file(const char *filename, const char *fifo_dir_in, const char *fifo_dir_out, ServerInfo servers[HANDLER_SERVER]) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        perror("Erreur ouverture fichier");
        return -1;
    }

    int count = 0;
    char line[MAX_LINE];

    while (fgets(line, sizeof(line), file) && count < HANDLER_NB) {
        char name[FICHIER_FILE_SIZE];
        int number;

        if (sscanf(line, " \"%[^\"]\" %d", name, &number) == 2) {
            char clean_name[FICHIER_FILE_SIZE];
            strncpy(clean_name, name, sizeof(clean_name));
            clean_name[sizeof(clean_name) - 1] = '\0';

            for (char *p = clean_name; *p; p++) {
                if (*p == ' ') *p = '_';
            }

            char fifo_path_in[FICHIER_FILE_SIZE];
            char fifo_path_out[FICHIER_FILE_SIZE];

            snprintf(fifo_path_in, sizeof(fifo_path_in), "%s/%s_%d", fifo_dir_in, clean_name, number);
            snprintf(fifo_path_out, sizeof(fifo_path_out), "%s/%s_%d", fifo_dir_out, clean_name, number);

            if (mkfifo(fifo_path_in, 0666) == -1) {
                if (errno != EEXIST) {
                    perror("Erreur mkfifo");
                    continue;
                }
            }

            if (mkfifo(fifo_path_out, 0666) == -1) {
                if (errno != EEXIST) {
                    perror("Erreur mkfifo");
                    continue;
                }
            }

            strncpy(servers[count].file_path_in, fifo_path_in, FICHIER_FILE_SIZE);
            servers[count].file_path_in[FICHIER_FILE_SIZE - 1] = '\0';
            strncpy(servers[count].file_path_out, fifo_path_out, FICHIER_FILE_SIZE);
            servers[count].file_path_out[FICHIER_FILE_SIZE - 1] = '\0';
            servers[count].id = number;

            count++;
        } else {
            fprintf(stderr, "Ligne ignorée (format invalide) : %s", line);
        }
    }

    fclose(file);
    return count;
}

void wait_for_file_removal(const char *filename) {
    struct timespec delay;
    delay.tv_sec = 0;
    delay.tv_nsec = 200000000;
    while (access(filename, F_OK) == 0) {
        printf("File always exist, wait ....\n");
        nanosleep(&delay, NULL);
    }
    printf("File delete.\n");
}

void clean_routage(message msg,RoutingEntry *rt,Pipe **pipes,int i1) {
    routing_remove(msg.server, msg.site, msg.menu,rt->client_pipe_name_in);
    pipe_free(pipes[i1]);
    pipes[i1] = NULL;
}

int is_cancel_flag(const char *str) {
    const char *expected = "|D|1111|1111|1111||";
    return strcmp(str, expected) == 0;
}

#endif //ROUTAGE_H
