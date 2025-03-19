#ifndef MESSAGE_H
#define MESSAGE_H

typedef struct message {
    char type;
    unsigned server;
    unsigned site;
    unsigned menu;
    char *content;
} message;

// Initialize message
void message_init(message *self, char type, unsigned server, unsigned site, unsigned menu, char *content);

// Create a new message
message *message_new(char type, unsigned server, unsigned site, unsigned menu, char *content);

// Format a message to be printed as debug
char *message_format(const message *self);

// Convert a message into its string representation
char *message_to_string(const message *self);

// Convert a string into a message
//    0 => Success
//   -1 => Invalid format
//   -2 => Invalid type (not in [D, E, R])
//   -3 => Other error
int message_from_string(message *self, const char *string);

/* modify self into an error and return it's string
    /!\ self is modified /!\ */
char *message_create_error_string(message *self, char *error);

/* Free message */
void message_free(message *self);

#endif // MESSAGE_H
