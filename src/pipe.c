#include "headers/pipe.h"
#include "headers/log.h"
#include <sys/stat.h>
#include <sys/types.h>
#include <string.h>
/* ToDo: Add/Remove includes as needed */

#include <stddef.h> // for NULL
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

void pipe_init(Pipe *self, const char *name_in, const char *name_out) {
	self->ds_file_open = -1;
    self->ds_file_write = -1;
    self->name_in_pipe = strdup(name_in);
    self->name_out_pipe = strdup(name_out);
}

Pipe *pipe_new(const char *name_in, const char *name_out) {
  	Pipe *new_pipe = (Pipe*)malloc(sizeof(Pipe));
  	pipe_init(new_pipe, name_in, name_out);
  	return new_pipe;
}

char *pipe_format(const Pipe *self) {
  	int len = 24 + 2 * 4;
  	len += strlen(self->name_in_pipe);
  	len += strlen(self->name_out_pipe);


  	char *result = malloc(len * sizeof(char));
  	if (result == NULL) {
  	  log_error("Can't allocate %d char: %s", len, strerror(errno));
  	  return NULL;
  	}

  	sprintf(result, "Pipe{in: '%s':% *d, out: '%s':% *d}", self->name_in_pipe,
          4, self->ds_file_open, self->name_out_pipe, 4, self->ds_file_write);

  	return result;
}

int init_read(Pipe *self) {
	if (self->ds_file_open != -1) {
		return 0;
	}

	int ind = open(self->name_in_pipe, O_RDONLY | O_NONBLOCK);
	if (ind == -1) {
		log_error("Can't open %s: %s", self->name_in_pipe, strerror(errno));
		return -1;
	}

	self->ds_file_open = ind;
	return 0;
}


int pipe_read(Pipe *self, char buffer[], size_t size) {
  	if(init_read(self) == -1){
    	return -1;
	}
	int ind_read = read(self->ds_file_open, buffer, size);

    if(ind_read == -1){
      	log_set_level(LOG_FATAL);
    	log_error("<pipe_read> : Can't read from %s: %s", self->name_in_pipe, strerror(errno));
        log_set_level(LOG_INFO);
       	return -1;
    }
    buffer[ind_read] = '\0';
	if(ind_read > 0){
    	log_info("<pipe_read> : Read %d bytes from %s", ind_read, self->name_in_pipe);
    	log_info("<pipe_read> : Read : %s", buffer);
	}
  	return ind_read;
}

int init_write(Pipe *self) {
  	int ind = open(self->name_out_pipe, O_WRONLY | O_NONBLOCK);
  	if(ind == -1) {
		log_error("<init_write> : Can't open %s: %s", self->name_out_pipe, strerror(errno));
		return -1;
	}
	self->ds_file_write = ind;
	return 0;
}

int pipe_write(Pipe *self, char *to_send) {
	if(init_write(self) == -1){
		return -1;
	}

	int ind_write = write(self->ds_file_write, to_send, strlen(to_send));

	if(ind_write == -1){
    	log_error("<pip_write> : Can't write to %s: %s", self->name_out_pipe, strerror(errno));
    	return -1;
	}

    log_info("<pip_write> : %d bytes written to %s", ind_write, self->name_out_pipe);

  	return ind_write;
}

void pipe_destroy(Pipe *self) {
	if (self->ds_file_open != -1) {
		close(self->ds_file_open);
		self->ds_file_open = -1;
	}

	if (self->ds_file_write != -1) {
		close(self->ds_file_write);
		self->ds_file_write = -1;
	}

	free(self->name_in_pipe);
	free(self->name_out_pipe);
}

void pipe_free(Pipe *self) {
	if (self != NULL) {
		pipe_destroy(self);
		free(self);
	}
}

#ifdef TEST

#include <assert.h> // assert
#include <stdlib.h> // free
#include <string.h> // for strcmp

const char *TEST_PIPE_NAME = "Pipe_file/test.fifo";

void test_pipe_init() {
  	Pipe p;
  	pipe_init(&p, TEST_PIPE_NAME, TEST_PIPE_NAME);
  	pipe_destroy(&p);
  	log_info("Init test Ok.");
}

void test_pipe_new() {
  	Pipe *p = pipe_new(TEST_PIPE_NAME, TEST_PIPE_NAME);
  	assert(p != NULL);
  	pipe_free(p);
  	log_info("New test Ok.");
}

void test_pipe_format() {
  	Pipe p;
  	pipe_init(&p, TEST_PIPE_NAME, TEST_PIPE_NAME);
  	char *s = pipe_format(&p);
  	assert(s != NULL);
  	log_debug("Debug pipe: \"%s\"\n", s);
  	free(s);
  	pipe_destroy(&p);
  	log_info("Format test Ok.");
}

void test_pipe_write_read() {
  	Pipe p;
  	char buffer[256];
  	buffer[0] = '\0';
  	pipe_init(&p, TEST_PIPE_NAME, TEST_PIPE_NAME);

  	// When in Blocking mode, Named pipe need to be opened before writing
  	int res = pipe_read(&p, buffer, 256);
  	assert(res == 0);

  	res = pipe_write(&p, "foo");
  	assert(res == 3);

  	res = pipe_read(&p, buffer, 256);
  	assert(res == 3);

  	assert(strcmp(buffer, "foo") == 0);
  	pipe_destroy(&p);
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
