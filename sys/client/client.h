//
// Created by nico on 24/03/25.
//
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include "../../src/headers/message.h"
#include "../../src//headers/pipe.h"
#include "../../src/headers/log.h"

#define BUFSIZE 1024
#define MAX_CLIENT 4
#define CANCEL_FLAG "|D|0321|0201|0011||"
#ifndef CLIENT_H
#define CLIENT_H

int delete_pipe_file(const char *filename) {
    if (remove(filename) == 0) {
        //printf("Pipe %s remove.\n",filename);
    } else {
        perror("Pipe file not removed");
        return -1;
    }
    return 1;
}

void delete_all_pipe_file(const char *filename1,const char *filename2) {
    delete_pipe_file(filename1);
    delete_pipe_file(filename2);
}

void send_cancel_flag(Pipe *pipe) {
    pipe_write(pipe,CANCEL_FLAG);
}

void direct_send(const char *send_message, const char *receive_message, const char *message_to_send) {
    Pipe client_connect;

    pipe_init(&client_connect, receive_message,send_message);

    char reponse[BUFSIZE];

    unsigned id_serveur = 0, id_site =0, id_menu = 0;
    if(sscanf(message_to_send, "|%4u|%4u|%4u", &id_serveur, &id_site, &id_menu) != 3){
        log_error("Error format from stdin");
        send_cancel_flag(&client_connect);
        delete_all_pipe_file(send_message, receive_message);
        return;
    }

    message *message = message_new('D', id_serveur, id_site, id_menu, "");

    if(message == NULL){
        log_error("Error message creation");
        send_cancel_flag(&client_connect);
        delete_all_pipe_file(send_message, receive_message);
        return;
    }

    char *message_string = message_to_string(message);

    if(message_string == NULL){
        log_error("Error message formatting");
        free(message_string);
        send_cancel_flag(&client_connect);
        delete_all_pipe_file(send_message, receive_message);
        return;
    }

    log_info("Message send to pipe : %s", message_string);

    if(pipe_write(&client_connect, message_string) == -1){
        log_error("Error pipe write");
        send_cancel_flag(&client_connect);
        delete_all_pipe_file(send_message, receive_message);
        return;
    }

    log_info("Attente de la réponse");
    int envoie_reponse;

    do {
        envoie_reponse = pipe_read(&client_connect, reponse, BUFSIZE);
    } while (envoie_reponse <= 0);

    log_info("Réponse du serveur : %s\n", reponse);

    pipe_destroy(&client_connect);
    free(message_string);
    free(message);
    delete_all_pipe_file(send_message, receive_message);
}

void message_client(const char *send_message, const char *receive_message) {

    Pipe client_connect;

    pipe_init(&client_connect, receive_message,send_message);

    char buffer[BUFSIZE];
    char reponse[BUFSIZE];

    fprintf(stdout, "Scan the QR code (format : |1111|1111|1111)\nQR code : ");

    if (fgets(buffer, BUFSIZE, stdin) == NULL) {
        log_error("Error reading from stdin");
        delete_all_pipe_file(send_message, receive_message);
        return;
    }

    buffer[strcspn(buffer, "\n")] = 0;

    unsigned id_serveur = 0, id_site =0, id_menu = 0;

    if(sscanf(buffer, "|%4u|%4u|%4u", &id_serveur, &id_site, &id_menu) != 3){
        log_error("Error format from stdin");
        send_cancel_flag(&client_connect);
        delete_all_pipe_file(send_message, receive_message);
        return;
    }

    message *message = message_new('D', id_serveur, id_site, id_menu, "");

    if(message == NULL){
        log_error("Error message creation");
        send_cancel_flag(&client_connect);
        delete_all_pipe_file(send_message, receive_message);
        return;
    }

    char *message_string = message_to_string(message);

    if(message_string == NULL){
        log_error("Error message formatting");
        free(message_string);
        send_cancel_flag(&client_connect);
        delete_all_pipe_file(send_message, receive_message);
        return;
    }

    log_info("Message send to pipe : %s", message_string);

    if(pipe_write(&client_connect, message_string) == -1){
        log_error("Error pipe write");
        send_cancel_flag(&client_connect);
        delete_all_pipe_file(send_message, receive_message);
        return;
    }

    log_info("Attente de la réponse");
    int envoie_reponse;

    do {
        envoie_reponse = pipe_read(&client_connect, reponse, BUFSIZE);
    } while (envoie_reponse <= 0);

    log_info("Réponse du serveur : %s\n", reponse);

    pipe_destroy(&client_connect);
    free(message_string);
    free(message);
    delete_all_pipe_file(send_message, receive_message);
}

#endif //CLIENT_H
