#include "headers/pipe.h"
#include "headers/log.h"
#include <sys/stat.h>
#include <sys/types.h>
/* ToDo: Add/Remove includes as needed */

#include <stddef.h> // for NULL
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

int INDEX_FOO = 0;
int INDEX_BAR = 0;
#define FOO_TUBE_PATH "../Pipe_file/Foo/"
#define BAR_TUBE_PATH "../Pipe_file/Bar/"

void pipe_init(Pipe *self, char *message) {
  char file_path_foo[256];
  char file_path_bar[256];
  sprintf(file_path_foo, "%sFoo%d.tube", FOO_TUBE_PATH, INDEX_FOO);
  sprintf(file_path_bar, "%sBar%d.tube", BAR_TUBE_PATH, INDEX_BAR);
  self->ds_file_open = open(file_path_foo,O_RDONLY);
  self->ds_file_write = open(file_path_bar,O_WRONLY);
  self->message = message;
}

Pipe *pipe_new(char *message) {
  Pipe *new_pipe = (Pipe*)malloc(sizeof(Pipe));
  new_pipe->message = message;
  return new_pipe;
}

char *pipe_format(const Pipe *self) {
  /* ToDo */
  return NULL;
}

int pipe_read(Pipe *self, char buffer[], size_t size) {
  /* ToDo */
  return -1;
}

int pipe_write(Pipe *self, char *to_send) {
  /* ToDo */
  return -1;
}

void pipe_free(Pipe *self) { /* ToDo */ }

#ifdef TEST

#include <assert.h> // assert
#include <stdlib.h> // free
#include <string.h> // for strcmp

const char *TEST_PIPE_NAME = "/tmp/test.fifo";

void test_pipe_init() {
  Pipe p;
  pipe_init(&p, "test");
  pipe_free(&p);
  log_info("Init test Ok.");
}

void test_pipe_new() {
  Pipe *p = pipe_new("test");
  assert(p != NULL);
  pipe_free(p);
  log_info("New test Ok.");
}

void test_pipe_format() {
  Pipe p;
  pipe_init(&p,"test");
  char *s = pipe_format(&p);
  assert(s != NULL);
  log_debug("Debug pipe: \"%s\"\n", s);
  free(s);
  pipe_free(&p);
  log_info("Format test Ok.");
}

void test_pipe_write_read() {
  Pipe p;
  char buffer[256];
  buffer[0] = '\0';
  pipe_init(&p,"test");

  // When in Blocking mode, Named pipe need to be opened before writing
  int res = pipe_read(&p, buffer, 256);
  assert(res == 0);

  res = pipe_write(&p, "foo");
  assert(res == 3);

  res = pipe_read(&p, buffer, 256);
  assert(res == 3);

  assert(strcmp(buffer, "foo") == 0);
  pipe_free(&p);
  log_info("Write/Read test Ok.");
}

void create_fifo() {
  int res = mkfifo(TEST_PIPE_NAME, S_IRWXU);
  if (res != 0) {
    switch (errno) {
    case EEXIST:
      log_warn("Fifo '%s': File exists", TEST_PIPE_NAME);
      return;
    default:
      log_error("Can't create fifo '%s': %s", TEST_PIPE_NAME, strerror(errno));
      exit(EXIT_FAILURE);
    }
  }
}

// Main function
int main() {
  create_fifo();

  log_info("Running unit tests");

  test_pipe_init();
  test_pipe_new();
  test_pipe_format();
  test_pipe_write_read();

  log_info("All tests passed!");

  unlink(TEST_PIPE_NAME);

  return 0;
}
#endif // TEST
