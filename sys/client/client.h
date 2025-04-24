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
#define CANCEL_FLAG "|D|1111|1111|1111||"
#ifndef CLIENT_H
#define CLIENT_H

int delete_pipe_file(const char *filename) {
    if (remove(filename) == 0) {
        printf("Pipe %s remove.\n",filename);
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
#endif //CLIENT_H
