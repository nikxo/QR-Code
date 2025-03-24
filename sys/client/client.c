//
// Created by nico on 24/03/25.
//
#include "client.h"
#include "../../src/headers/message.h"
#include "../../src//headers/pipe.h"
#include "../../src/headers/log.h"

#define BUFSIZE 256

int validation (const char *id){
  if(strlen(id) != 4){
    return 0;
   }
   for(int i = 0; i < 4; i++){
     if(id[i] < '0' || id[i] > '9'){
       return 0;
     }
   }
   return 1;
  }
}

int main(){
    Pipe *new_pipe = pipe_new("demande_du_client.fifo", "reponse_pour_client.fifo");

    /*Lecture de lentree et detection erreur*/
    char input[BUFSIZE];
    printf("Please enter IDs (Server Location Menu) Separated by spaces :\n");
    if(fgets(input, BUFSIZE, stdin) == NULL){
      printf("Error reading from stdin\n");
      pipe_free(new_pipe);
      return EXIT_FAILURE;
    }

    char id_server[5];
    char id_lieu[5];
    char id_menu[5];
    if(sscanf(input, "%4s %4s %4s", id_server, id_lieu, id_menu) != 3){}

}