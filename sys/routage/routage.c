//
// Created by nico on 24/03/25.
//

#include "routage.h"

int main(int argc, char *argv[]) {
    ServerInfo server[HANDLER_SERVER];
    Pipe **pipes_client = malloc(HANDLER_NB * sizeof(Pipe*));
    Pipe **pipes_server = malloc(HANDLER_NB * sizeof(Pipe*));

    int nb_server = create_fifos_from_file("sys/routage/Server_list.txt","Pipe_file/Server/In","Pipe_file/Server/Out",server);
    init_server_pipe(pipes_server,server,nb_server);
    while (true) {
        char fichiers_tab[HANDLER_NB][FICHIER_FILE_SIZE];
        char *rs = multi_pipe_read_client();
        char message_from_client[MESSAGE_SIZE];
        char message_from_data[MESSAGE_SIZE];
        int nb_fichiers = result_into_array(rs, fichiers_tab);

        init_multi_pipe(pipes_client,fichiers_tab,nb_fichiers);

        for (int i = 0; i < nb_fichiers ; i++) {
            if (pipes_client[i]->ds_file_open == 1) {
                continue;
            }

            log_set_level(LOG_FATAL);
            int read_rt = pipe_read(pipes_client[i], message_from_client, MESSAGE_SIZE);
            log_set_level(LOG_INFO);

            if (read_rt > 0) {
                message msg;
                if (message_from_string(&msg, message_from_client) == 0) {
                    if (is_cancel_flag(message_from_client)) {
                        log_error("Cancel flag detect form %s",pipes_client[i]->name_in_pipe);
                        wait_for_file_removal(pipes_client[i]->name_in_pipe);
                        pipes_client[i] = NULL;
                        continue;
                    }
                    routing_add(msg.server, msg.site, msg.menu, pipes_client[i]->name_out_pipe);
                    RoutingEntry *rt = routing_find(msg.server, msg.site, msg.menu);

                    if (rt) {
                        int wr = 0;
                        for (int i1=0; i1 < nb_server;i1++) {
                            if (rt->server == server[i1].id) {
                                log_info("Server Found : %d",server[i1].id);
                                wr = pipe_write(pipes_server[i1], message_from_client);
                                if (wr == -1) {
                                    char *error_str = message_create_error_string(&msg, "Pipe process error");
                                    pipe_write(pipes_client[i], error_str);
                                }
                            }
                        }
                        if (wr == 0) {
                            log_info("Server Not found : %d",rt->server);
                            char *error_str = message_create_error_string(&msg, "Unknow server");
                            pipe_write(pipes_client[i], error_str);
                            pipe_free(pipes_client[i]);
                        }
                    }else {
                        log_error("No entry table");
                        char *error_str = message_create_error_string(&msg, "Routing table error");
                        pipe_write(pipes_client[i], error_str);
                        pipe_free(pipes_client[i]);
                    }
                } else {
                    log_error("Message invalide : %s", message_from_client);
                    char *error_str = message_create_error_string(&msg, "Message invalide");
                    pipe_write(pipes_client[i], error_str);
                    pipe_free(pipes_client[i]);
                }
                message_free(&msg);
            }
        }
        for (int i = 0; i < nb_server; i++) {

            log_set_level(LOG_FATAL);
            int read_rt = pipe_read(pipes_server[i], message_from_data, MESSAGE_SIZE);
            log_set_level(LOG_INFO);
            message msg;
            if (read_rt > 0) {
                if (message_from_string(&msg, message_from_data) == 0) {
                    RoutingEntry *rt = routing_find(msg.server,msg.site,msg.menu);
                    if (rt) {
                        int wr = 0;
                        for (int i1=0; i1 < nb_fichiers;i1++) {
                            log_info("Client in : %s Client Out : %s",rt->client_pipe_name_in,pipes_client[i1]->name_out_pipe);
                            if ( strcmp(rt->client_pipe_name_in,pipes_client[i1]->name_out_pipe) == 0 ) {
                                wr = pipe_write(pipes_client[i1], message_from_data);
                                wait_for_file_removal(rt->client_pipe_name_in);
                                clean_routage(msg,rt,pipes_client,i1);
                            }
                            if (wr == -1) {
                                char *error_str = message_create_error_string(&msg, "Pipe process error");
                                pipe_write(pipes_client[i], error_str);
                                clean_routage(msg,rt,pipes_client,i1);
                            }
                        }
                    }else {
                        log_error("No entry table");
                        char *error_str = message_create_error_string(&msg, "No entry table");
                        pipe_write(pipes_client[i], error_str);
                    }
                }else {
                    log_error("Message invalide : %s", message_from_data);
                    char *error_str = message_create_error_string(&msg, "Message invalide");
                    pipe_write(pipes_client[i], error_str);
                }
            }
        }
    }
    return 0;
}
