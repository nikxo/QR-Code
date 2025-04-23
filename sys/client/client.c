//
// Created by nico on 24/03/25.
//

/*Importation de toutes les classes*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include "client.h"
#include "../../src/headers/message.h"
#include "../../src//headers/pipe.h"
#include "../../src/headers/log.h"

#define BUFSIZE 1024
#define MAX_CLIENT 4

void message_client(const char *send_message, const char *receive_message){
  /*Creation du pipe client*/
  Pipe client_connect;

  /*Initialisation du pipe*/
  /*Pipe denvoie : send_message
	Pipe de reception : receive_message*/
  pipe_init(&client_connect, send_message, receive_message);

  char buffer[BUFSIZE];

  /*Afficher un message pour que le user scan*/
  fprintf(stdout, "Scan the QR code (format : |1111|1111|1111)\nQR code :");


  /*Erreur si on rencontre un problème de lecture*/
  if (fgets(buffer, BUFSIZE, stdin) == NULL) {
    log_error("Error reading from stdin");
    return;
  }

  /*Supprime les saut de ligne en fin de ligne en cherchant le \n et en le remplacant par \0*/
  buffer[strcspn(buffer, "\n")] = 0;

  /*Declaration de variable qui stockerons chacun des codes*/
  unsigned id_serveur = 0, id_site =0, id_menu = 0;

  /*Voir si on a bien 3 codes de 4 chiffres separe par des pipe*/
  if(sscanf(buffer, "|%4u|%4u|%4u", &id_serveur, &id_site, &id_menu) != 3){
    log_error("Error format from stdin");
    return;
  }

  /*Creation dun nouveau message avec le caractère D -> Demande*/
  message *message = message_new('D', id_site, id_serveur, id_menu, "");

  /*Verifier si le message nest pas vide*/
  if(message == NULL){
    log_error("Error message creation");
    return;
  }

  /*Convertir le message en chaine de caractère*/
  char *message_string = message_to_string(message);

  /*Verifier si le formattage du message a bien fonctionne*/
  if(message_string == NULL){
    log_error("Error message formatting");
    free(message_string);
    return;
  }

  /*Supprimer apres le test*/
  /*Permet de verifier quel message a ete formate et va etre envoye*/
  log_info("Message send to pipe : %s", message_string);

  /*Envoie du message dans le pipe nomme a laide du pipe_write*/
  if(pipe_write(&client_connect, message_string) == -1){
    log_error("Error pipe write");
    free(message_string);
    return;
  }

  /*Liberer la memoire*/
  free(message_string);
  message_free(message);
}

int main(){
  char send_message[BUFSIZE], receive_message[BUFSIZE];
  int client_id = -1;

  for(int i = 0; i <= MAX_CLIENT; i++){
  snprintf(send_message, sizeof(send_message), "Pipe_file/Write_From_Routage/client_%d.fifo", i);
    	if(access(send_message, F_OK) != 0){
          client_id = i;
          break;
        }
  }

  if(client_id == -1){
    fprintf(stderr, "Client %d doesn't exist, all clients number are taken", client_id);
    return 1;
  }

  snprintf(receive_message, sizeof(receive_message), "Pipe_file/Read_From_Routage/client_%d.fifo", client_id);

  if(mkfifo(receive_message, 0666) == -1){
    log_error("Error receive_message mkfifo");
    return 1;
  }

  if(mkfifo(send_message, 0666) == -1){
    log_error("Error send_message kfifo");
    return 1;
  }

  printf("------Client lancé (ID %d)------\n",client_id);
  message_client(send_message, receive_message);
  return 0;
}