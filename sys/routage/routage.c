#include "routage.h"
#include <pthread.h>
#include <stdbool.h>

static Pipe **pipes_client;
static Pipe **pipes_server;
static ServerInfo server_list[HANDLER_SERVER];
static int nb_server = 0;

static pthread_mutex_t routing_mutex = PTHREAD_MUTEX_INITIALIZER;


void *client_handler(void *arg) {
    (void)arg;
    char message_from_client[MESSAGE_SIZE];
    char fichiers_tab[HANDLER_NB][FICHIER_FILE_SIZE];

    while (true) {
        pthread_mutex_lock(&routing_mutex);
        init_multi_pipe(pipes_client);
        pthread_mutex_unlock(&routing_mutex);

        for (int i = 0; i < HANDLER_NB; i++) {
            pthread_mutex_lock(&routing_mutex);
            Pipe *pipe = pipes_client[i];
            pthread_mutex_unlock(&routing_mutex);
            if (pipe == NULL || pipe->ds_file_open == 1) {
                continue;
            }

            log_set_level(LOG_FATAL);
            int read_rt = pipe_read(pipe, message_from_client, MESSAGE_SIZE);
            log_set_level(LOG_INFO);

            if (read_rt > 0) {
                message msg;
                if (message_from_string(&msg, message_from_client) == 0) {
                    if (is_cancel_flag(message_from_client)) {
                        log_error("Cancel flag detect from %s", pipe->name_in_pipe);
                        wait_for_file_removal(pipe->name_in_pipe);
                        pthread_mutex_lock(&routing_mutex);
                        pipes_client[i] = NULL;
                        pthread_mutex_unlock(&routing_mutex);
                        message_free(&msg);
                        continue;
                    }

                    pthread_mutex_lock(&routing_mutex);
                    routing_add(msg.server, msg.site, msg.menu, pipe->name_out_pipe);
                    RoutingEntry *rt = routing_find(msg.server, msg.site, msg.menu);
                    pthread_mutex_unlock(&routing_mutex);

                    if (rt) {
                        int wr = 0;
                        for (int j = 0; j < nb_server; j++) {
                            if (rt->server == server_list[j].id) {
                                log_info("Server Found: %d", server_list[j].id);
                                wr = pipe_write(pipes_server[j], message_from_client);
                                if (wr == -1) {
                                    char *error_str = message_create_error_string(&msg, "Pipe process error");
                                    pipe_write(pipe, error_str);
                                }
                            }
                        }
                        if (wr == 0) {
                            log_info("Server Not found: %d", rt->server);
                            char *error_str = message_create_error_string(&msg, "Unknown server");
                            pipe_write(pipe, error_str);
                            pthread_mutex_lock(&routing_mutex);
                            pipe_free(pipe);
                            pipes_client[i] = NULL;
                            pthread_mutex_unlock(&routing_mutex);
                        }
                    } else {
                        log_error("No entry in routing table");
                        char *error_str = message_create_error_string(&msg, "Routing table error");
                        pipe_write(pipe, error_str);
                        pthread_mutex_lock(&routing_mutex);
                        pipe_free(pipe);
                        pipes_client[i] = NULL;
                        pthread_mutex_unlock(&routing_mutex);
                    }
                } else {
                    log_error("Invalid message: %s", message_from_client);
                    char *error_str = message_create_error_string(&msg, "Invalid message");
                    pipe_write(pipe, error_str);
                    pthread_mutex_lock(&routing_mutex);
                    pipe_free(pipe);
                    pipes_client[i] = NULL;
                    pthread_mutex_unlock(&routing_mutex);
                }
                message_free(&msg);
            }
        }

        struct timespec delay = {0, 100000000}; // 100ms
        nanosleep(&delay, NULL);
    }
    return NULL;
}

void *server_handler(void *arg) {
    (void)arg;
    char message_from_data[MESSAGE_SIZE];

    while (true) {
        for (int i = 0; i < nb_server; i++) {
            log_set_level(LOG_FATAL);
            int read_rt = pipe_read(pipes_server[i], message_from_data, MESSAGE_SIZE);
            log_set_level(LOG_INFO);

            if (read_rt > 0) {
                message msg;
                if (message_from_string(&msg, message_from_data) == 0) {
                    pthread_mutex_lock(&routing_mutex);
                    RoutingEntry *rt = routing_find(msg.server, msg.site, msg.menu);
                    pthread_mutex_unlock(&routing_mutex);
                    if (rt) {
                        int wr = 0;
                        for (int j = 0; j < HANDLER_NB; j++) {
                            pthread_mutex_lock(&routing_mutex);
                            Pipe *cli_pipe = pipes_client[j];
                            pthread_mutex_unlock(&routing_mutex);
                            if (cli_pipe != NULL && strcmp(rt->client_pipe_name_in, cli_pipe->name_out_pipe) == 0) {
                                wr = pipe_write(cli_pipe, message_from_data);
                                wait_for_file_removal(rt->client_pipe_name_in);
                                pthread_mutex_lock(&routing_mutex);
                                clean_routage(msg, rt, pipes_client, (char (*)[FICHIER_FILE_SIZE])message_from_data, j);
                                pthread_mutex_unlock(&routing_mutex);
                            }
                            if (wr == -1) {
                                char *error_str = message_create_error_string(&msg, "Pipe process error");
                                pipe_write(cli_pipe, error_str);
                                pthread_mutex_lock(&routing_mutex);
                                clean_routage(msg, rt, pipes_client, (char (*)[FICHIER_FILE_SIZE])message_from_data, j);
                                pthread_mutex_unlock(&routing_mutex);
                            }
                        }
                    } else {
                        log_error("No entry in routing table");
                        char *error_str = message_create_error_string(&msg, "No entry table");

                        pthread_mutex_lock(&routing_mutex);
                        pipe_write(pipes_client[i], error_str);
                        pthread_mutex_unlock(&routing_mutex);
                    }
                } else {
                    log_error("Invalid message: %s", message_from_data);
                    message msg;
                    message_from_string(&msg, message_from_data);
                    char *error_str = message_create_error_string(&msg, "Invalid message");
                    pthread_mutex_lock(&routing_mutex);
                    pipe_write(pipes_client[i], error_str);
                    pthread_mutex_unlock(&routing_mutex);
                }
            }
        }
        struct timespec delay = {0, 100000000};
        nanosleep(&delay, NULL);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    (void)argc; (void)argv;
    pipes_client = calloc(HANDLER_NB, sizeof(Pipe*));
    pipes_server = calloc(HANDLER_SERVER, sizeof(Pipe*));

    nb_server = create_fifos_from_file("sys/routage/Server_list.txt",
                                      "Pipe_file/Server/In",
                                      "Pipe_file/Server/Out",
                                      server_list);
    init_server_pipe(pipes_server, server_list, nb_server);

    pthread_t tid_client, tid_server;
    pthread_create(&tid_client, NULL, client_handler, NULL);
    pthread_create(&tid_server, NULL, server_handler, NULL);

    pthread_join(tid_client, NULL);
    pthread_join(tid_server, NULL);

    return 0;
}
