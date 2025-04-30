//
// Created by nico on 24/03/25.
//
#include "../../src/headers/message.h"
#include "../../src//headers/pipe.h"
#include "../../src/headers/log.h"
#include "../../src/headers/pipe.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#ifndef DATA_H
#define DATA_H


#define BUFFER_SIZE 1024

char* find_menu(const char* lieux_file, unsigned site_id, unsigned menu_id) {
    FILE* file = fopen(lieux_file, "r");
    if (!file) {
        log_error("Impossible d’ouvrir le fichier %s", lieux_file);
        return NULL;
    }

    char line[BUFFER_SIZE];
    while (fgets(line, sizeof(line), file)) {
        unsigned id;
        char label[BUFFER_SIZE];
        if (sscanf(line, "%u %[^\n]", &id, label) == 2) {
            if (id == menu_id) {
                fclose(file);
                return strdup(label);
            }
        }
    }

    fclose(file);
    return NULL;
}

char* find_menu_file(const char* lieux_filename, unsigned site_id) {
    FILE* file = fopen(lieux_filename, "r");
    if (!file) {
        log_error("Erreur d'ouverture du fichier de lieux: %s", lieux_filename);
        return NULL;
    }

    char name[BUFFER_SIZE], filename[BUFFER_SIZE];
    unsigned id;
    while (fscanf(file, "\"%[^\"]\" %u \"%[^\"]\"\n", name, &id, filename) == 3) {
        if (id == site_id) {
            fclose(file);
            return strdup(filename);
        }
    }

    fclose(file);
    return NULL;
}


#endif //DATA_H
