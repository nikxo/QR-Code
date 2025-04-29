//
// Created by nico on 24/03/25.
//

#include "client.h"

int main(int argc, char *argv[]){
	char send_message[BUFSIZE], receive_message[BUFSIZE];
	int client_id = -1;

	for(int i = 0; i < MAX_CLIENT; i++){
		usleep(rand() % 1000000);
		snprintf(send_message, sizeof(send_message), "Pipe_file/Client/Out/client_%d", i);
		if(access(send_message, F_OK) != 0){
			client_id = i;
			printf("id: %d\n", client_id);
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
	if (argc == 2) {
		direct_send(send_message,receive_message,argv[1]);
	}else if(argc > 2) {
		printf("Too many arguments\n");
		return 1;
	}else {
		message_client(send_message, receive_message);
	}


	return 0;
}