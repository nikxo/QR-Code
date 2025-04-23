//
// Created by nico on 24/03/25.
//

#include "routage.h"

int main(int argc, char *argv[]) {
    ServerInfo server[HANDLER_SERVER];
    Pipe **pipes_client = malloc(HANDLER_NB * sizeof(Pipe*));
    Pipe **pipes_server = malloc(HANDLER_NB * sizeof(Pipe*));
    char message_error[1024];

    int nb_server = create_fifos_from_file("sys/routage/Server_list.txt","Pipe_file/Server/In","Pipe_file/Server/Out",server);
    init_server_pipe(pipes_server,server,nb_server);
    while (true) {
        char fichiers_tab[HANDLER_NB][FICHIER_FILE_SIZE];
        char *rs = multi_pipe_read_client();
        int nb_fichiers = result_into_array(rs, fichiers_tab);
        /*if (nb_fichiers > 0) {
            printf("\nNombre de fichiers trouvés : %d\n", nb_fichiers);
            for (int i = 0; i < nb_fichiers; i++) {
                printf("Fichier %d : %s\n", i, fichiers_tab[i]);
            }
        }*/

        init_multi_pipe(pipes_client,fichiers_tab,nb_fichiers);
        char message_from_client[MESSAGE_SIZE];
        char message_from_data[MESSAGE_SIZE];

        for (int i = 0; i < nb_fichiers ; i++) {
            if (pipes_client[i]->ds_file_open == 1) {
                continue;
            }
            int read_rt = pipe_read(pipes_client[i], message_from_client, MESSAGE_SIZE);
            if (read_rt > 0) {
                message msg;
                if (message_from_string(&msg, message_from_client) == 0) {
                    routing_add(msg.server, msg.site, msg.menu, pipes_client[i]->name_out_pipe);

                    RoutingEntry *rt = routing_find(msg.server, msg.site, msg.menu);
                    if (rt) {
                        int wr = 0;
                        for (int i1=0; i1 < nb_server;i1++) {
                            if (rt->server == server[i1].id) {
                                log_info("Server Found : %d",server[i1].id);
                                wr = pipe_write(pipes_server[i1], message_from_client);
                                if (wr == -1) {
                                    strcpy(message_error,error_format(msg.server,msg.site,msg.menu,'P'));
                                    pipe_write(pipes_client[i], message_error);
                                }
                            }
                        }
                        if (wr == 0) {
                            log_info("Server Not found : %d",rt->server);
                            strcpy(message_error,error_format(msg.server,msg.site,msg.menu,'S'));
                            pipe_write(pipes_client[i], message_error);
                        }
                    }else {
                        log_error("No entry table");
                        strcpy(message_error,error_format(msg.server,msg.site,msg.menu,'R'));
                        pipe_write(pipes_client[i], message_error);
                    }
                } else {
                    log_error("Message invalide : %s", message_from_client);
                    strcpy(message_error,error_format(msg.server,msg.site,msg.menu,0));
                    pipe_write(pipes_client[i], message_error);
                }
                message_free(&msg);
            }
        }
        for (int i = 0; i < nb_server; i++) {
            if (pipes_server[i]->ds_file_open == 1) {
                continue;
            }
            int read_rt = pipe_read(pipes_server[i], message_from_data, MESSAGE_SIZE);
            if (read_rt > 0) {
                message msg;
                if (message_from_string(&msg, message_from_data) == 0) {
                    RoutingEntry *rt = routing_find(msg.server,msg.site,msg.menu);
                    if (rt) {
                        int wr = 0;
                        for (int i1=0; i1 < nb_fichiers;i1++) {
                            if ( strcmp(rt->client_pipe_name_in,pipes_client[i1]->name_out_pipe) == 0 ) {
                                wr = pipe_write(pipes_client[i1], message_from_data);
                            }
                            if (wr == -1) {
                                strcpy(message_error,error_format(msg.server,msg.site,msg.menu,'P'));
                                pipe_write(pipes_client[i], message_error);
                            }else {
                                routing_remove(msg.server, msg.site, msg.menu);
                            }
                        }
                    }
                }else {
                    log_error("No entry table");
                    strcpy(message_error,error_format(msg.server,msg.site,msg.menu,'R'));
                    pipe_write(pipes_client[i], message_error);
                }
            }
        }
    }
    return 0;
}
