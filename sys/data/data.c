
#include "data.h"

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
