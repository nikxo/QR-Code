
#include "data.h"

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

int main(int argc, const char **argv) {
    if (argc != 5) {
        fprintf(stderr, "Usage: %s <tube_in> <tube_out> <Lieux> <menus>\n", argv[0]);
        return 1;
    }

    const char *tube_in = argv[1];
    const char *tube_out = argv[2];
    const char *lieux_file = argv[3];
    const char *menus_file = argv[4];

    Pipe *pipe = pipe_new(tube_in, tube_out);
    log_info("Serveur de données initialisé (IN: %s, OUT: %s)", tube_in, tube_out);

    char buffer[BUFFER_SIZE];
    message msg;

    while (1) {
      	log_set_level(LOG_FATAL);
        int res = pipe_read(pipe, buffer, BUFFER_SIZE - 1);
      	log_set_level(LOG_INFO);

        if (res <= 0) {
            sleep(1);  // Pour éviter un spinlock si lecture échoue
            continue;
        }

        if (message_from_string(&msg, buffer) != 0) {
            log_warn("Message invalide reçu: %s", buffer);
            continue;
        }

        if (msg.type != 'D') {
            log_warn("Type de message non supporté: %c", msg.type);
            continue;
        }

        char *menu_path = find_menu_file(lieux_file, msg.site);
        if (!menu_path) {
            char *error_str = message_create_error_string(&msg, "Lieu introuvable");
            pipe_write(pipe, error_str);
            free(error_str);
            continue;
        }

        char *menu = find_menu(menu_path, msg.site, msg.menu);
        if (!menu) {
            char *error_str = message_create_error_string(&msg, "Menu introuvable");
            pipe_write(pipe, error_str);
            free(menu_path);
            free(error_str);
            continue;
        }

        message *response = message_new('R', msg.server, msg.site, msg.menu, menu);
        char *response_str = message_to_string(response);
        pipe_write(pipe, response_str);

    }

    pipe_free(pipe);
    return 0;
}
