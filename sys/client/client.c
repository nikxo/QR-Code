//
// Created by nico on 24/03/25.
//


#include "client.h"


void message_client(const char *send_message, const char *receive_message){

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
		/*if (envoie_reponse <= 0) {
			usleep(2000000);
		}*/
	} while (envoie_reponse <= 0);

	printf("Réponse du serveur : %s\n", reponse);

	pipe_destroy(&client_connect);
	delete_all_pipe_file(send_message, receive_message);
}


int main(){
	char send_message[BUFSIZE], receive_message[BUFSIZE];
	int client_id = -1;

	for(int i = 0; i < MAX_CLIENT; i++){
	snprintf(send_message, sizeof(send_message), "Pipe_file/Client/Out/client_%d", i);
		if(access(send_message, F_OK) != 0){
			client_id = i;
			break;
		}
	}

	if(client_id == -1){
		fprintf(stderr, "Client %d doesn't exist, all clients number are taken", client_id);
		return 1;
	}

	snprintf(receive_message, sizeof(receive_message), "Pipe_file/Client/In/client_%d", client_id);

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