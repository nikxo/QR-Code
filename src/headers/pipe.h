#ifndef PIPE_H
#define PIPE_H

#include <sys/types.h> // for size_t

typedef struct Pipe {
  int ds_file_open ;
  int ds_file_write ;
  char *name_in_pipe ;
  char *name_out_pipe ;
} Pipe;

// Initialize a Pipe
void pipe_init(Pipe *self, const char *name_in, const char *name_out);

// Create a new Pipe
Pipe *pipe_new(const char *name_in, const char *name_out);

// Format a Pipe to be printed as debug
char *pipe_format(const Pipe *self);

// Read from a Pipe
//   positive => Success: number of bytes read
//   negative => Error
int pipe_read(Pipe *self, char buffer[], size_t size);

// Write to a Pipe
//  positive => Success: number of bytes written
//  negative => Error
int pipe_write(Pipe *self, char *to_send);

/* Free a Pipe */
void pipe_free(Pipe *self);

/* Free internal Pipe */
void pipe_destroy(Pipe *self);

#endif // PIPE_H
