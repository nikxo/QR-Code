#include "headers/message.h"

#include <errno.h>  // for errno
#include <regex.h>  // for regex_t, regmatch_t, regcomp, regexec, regfree
#include <stddef.h> // for NULL, size_t
#include <stdio.h>
#include <stdlib.h> // for malloc, free, strtoul, exit, EXIT_FAILURE
#include <string.h> // for strerror, strndup, strlen

#include "headers/log.h" // for log_error, log_info, log_debug

// ------------------------------------------------------------------
//   Constants

const char *pattern =
    "^\\|([^|])\\|([0-9]{4})?\\|([0-9]{4})?\\|([0-9]{4})?\\|(.*)\\|$";
const size_t nmatch = 6;

// ------------------------------------------------------------------
//  Functions

void message_init(message *self, char type, unsigned server, unsigned site,
                  unsigned menu, char *content) {
  self->type = type;
  self->server = server;
  self->site = site;
  self->menu = menu;
  self->content = content;
}

// ------------------------------------------------------------------

message *message_new(char type, unsigned server, unsigned site, unsigned menu,
                     char *content) {
  message *result = malloc(sizeof(*result));
  if (result == NULL) {
    char *error = strerror(errno);
    log_error("message_new: '%s'", error);
    free(error);
    free(result);
    return NULL;
  }

  message_init(result, type, server, site, menu, content);

  return result;
}

// ------------------------------------------------------------------

char *message_format(const message *self) {
  char *result;
  if (self->content != NULL) {
    unsigned length = 69 + strlen(self->content);
    result = malloc(length * sizeof(char));
    sprintf(
        result,
        "message{type: %c, server: %04u, site: %04u, menu: %04u, content: "
        "'%s'}",
        //                1         2         3         4         5         6
        //       12345678901234567890123456789012345678901234567890123456789012345678
        self->type, self->server, self->site, self->menu, self->content);
  } else {
    result = malloc(56 * sizeof(char));
    sprintf(
        result, "message{type: %c, server: %04u, site: %04u, menu: %04u}",
        //                           1         2         3         4         5
        //                  1234567890123456789012345678901234567890123456789012345
        self->type, self->server, self->site, self->menu);
  }
  return result;
}

// ------------------------------------------------------------------

char *message_to_string(const message *self) {
  unsigned length = 20;
  char *result = NULL;
  switch (self->type) {
  case 'D':
    result = malloc(length * sizeof(char));
    sprintf(result, "|D|%04u|%04u|%04u||", self->server, self->site,
            self->menu);
    break;
  case 'R':
    length += strlen(self->content);
    result = malloc(length * sizeof(char));
    sprintf(result, "|R|%04u|%04u|%04u|%s|", self->server, self->site,
            self->menu, self->content);
    break;
  case 'E':
    if (self->server == 0) {
      length += strlen(self->content) - 12;
      result = malloc(length * sizeof(char));
      sprintf(result, "|E||||%s|", self->content);
    } else if (self->site == 0) {
      length += strlen(self->content) - 8;
      result = malloc(length * sizeof(char));
      sprintf(result, "|E|%04u|||%s|", self->server, self->content);
    } else if (self->menu == 0) {
      length += strlen(self->content) - 4;
      result = malloc(length * sizeof(char));
      sprintf(result, "|E|%04u|%04u||%s|", self->server, self->site,
              self->content);
    } else {
      length += strlen(self->content);
      result = malloc(length * sizeof(char));
      sprintf(result, "|E|%04u|%04u|%04u|%s|", self->server, self->site,
              self->menu, self->content);
    }
    break;
  default:
    log_error("Should never happen... invalid message type");
    exit(EXIT_FAILURE);
  }
  return result;
}

// ------------------------------------------------------------------

unsigned get_unsigned(regmatch_t *match, const char *string) {
  if (match->rm_so != -1) {
    return strtoul(string + match->rm_so, NULL, 10);
  } else {
    return 0;
  }
}

int message_from_string(message *self, const char *string) {
  regex_t regex;
  regmatch_t matches[nmatch];

  // Nettoyage du message
  char cleaned[1024];
  strncpy(cleaned, string, sizeof(cleaned));
  cleaned[sizeof(cleaned) - 1] = '\0';
  cleaned[strcspn(cleaned, "\r\n")] = '\0';

  int ret = regcomp(&regex, pattern, REG_EXTENDED);
  if (ret != 0) {
    char buffer[255];
    regerror(ret, &regex, buffer, sizeof(buffer));
    log_error("Can't compile regex: '%s'", buffer);
    regfree(&regex);
    return -3;
  }

  ret = regexec(&regex, cleaned, nmatch, matches, 0);
  if (ret != 0) {
    char buffer[255];
    regerror(ret, &regex, buffer, sizeof(buffer));
    log_warn("'%s' can't match regex ('%s'): '%s'", cleaned, pattern, buffer);
    regfree(&regex);
    return -1;
  }

  self->type = cleaned[matches[1].rm_so];
  if (self->type != 'D' && self->type != 'E' && self->type != 'R') {
    log_warn("'%c' from '%s' is not a valid type", self->type, cleaned);
    regfree(&regex);
    return -2;
  }

  self->server = get_unsigned(&matches[2], cleaned);
  self->site = get_unsigned(&matches[3], cleaned);
  if (self->server == 0 && self->site != 0) {
    log_warn("Site without server: '%s'", cleaned);
    regfree(&regex);
    return -1;
  }

  self->menu = get_unsigned(&matches[4], cleaned);
  if (self->site == 0 && self->menu != 0) {
    log_warn("Menu without site: '%s'", cleaned);
    regfree(&regex);
    return -1;
  }

  if (matches[5].rm_so != -1 && matches[5].rm_so != matches[5].rm_eo) {
    self->content =
        strndup(cleaned + matches[5].rm_so, matches[5].rm_eo - matches[5].rm_so);
  } else {
    self->content = NULL;
  }

  if (self->type == 'R' && (self->content == NULL || strlen(self->content) < 1)) {
    log_warn("Empty content for response message");
    regfree(&regex);
    return -1;
  }

  if (self->type == 'E' && (self->content == NULL || strlen(self->content) < 1)) {
    log_warn("Empty content for error message");
    regfree(&regex);
    return -1;
  }

  regfree(&regex);
  return 0;
}


// ------------------------------------------------------------------

char *message_create_error_string(message *self, char *error) {
  self->type = 'E';
  free(self->content);
  self->content = error;
  return message_to_string(self);
}

// ------------------------------------------------------------------

void message_free(message *self) {
  free(self->content);
  self->content = NULL;
}

// ------------------------------------------------------------------
// Tests

#ifdef TEST

#include <assert.h> // assert
#include <stdlib.h> // free

// Valid messages
const char *request = "|D|1234|5678|9012||";
const char *response = "|R|1234|5678|9012|The menu|";
const char *error = "|E|1234|5678|9012|Error message|";
const char *empty_error = "|E||||Error message|";

// Invalid messages
const char *invalid = "toto";
const char *wrong_type = "|T|1234|5678|9012||";
const char *wrong_server = "|D|Toto|5678|9012||";
const char *short_server = "|D|123|5678|9012||";
const char *long_server = "|D|12345|5678|9012||";
const char *wrong_site = "|D|1234|Toto|9012||";
const char *short_site = "|D|1234|567|9012||";
const char *long_site = "|D|1234|56789|9012||";
const char *wrong_menu = "|D|1234|5678|Toto||";
const char *short_menu = "|D|1234|5678|901||";
const char *long_menu = "|D|1234|5678|90123||";
const char *empty_response = "|R|1234|5678|9012||";
const char *empty_text_error = "|E|1234|5678|9012||";
const char *server_text_error = "|E||5678|9012|Error|";
const char *site_text_error = "|E|1234||9012|Error|";

// Unit tests

void test_init() {
  message m;
  message_init(&m, 'D', 1234, 5678, 9012, "content");
  log_info("Init test Ok.");
}

void test_new() {
  message *m = message_new('D', 1234, 5678, 9012, "content");
  assert(m != NULL);
  free(m);
  log_info("New test Ok.");
}

void test_format() {
  message m;
  message_from_string(&m, request);
  char *s = message_format(&m);
  assert(s != NULL);
  log_debug("Debug message: \"%s\"", s);
  free(s);
  log_info("Format test Ok.");
}

void test_to_string(const char *string, const char *test_name) {
  message m;
  message_from_string(&m, string);
  char *s = message_to_string(&m);
  assert(strcmp(s, string) == 0);
  free(s);
  message_free(&m);
  log_info("%s to string test Ok.", test_name);
}

void test_create_error_string() {
  message m;
  message_from_string(&m, request);
  char *s = message_create_error_string(&m, "error");
  assert(s != NULL);
  assert(strcmp(s, "|E|1234|5678|9012|error|") == 0);
  free(s);
  log_info("Create error string test Ok.");
}

void test_message_from_string_valid(const char *string, char type,
                                    unsigned server, unsigned site,
                                    unsigned menu, const char *content,
                                    const char *test_name) {
  message m;
  int res = message_from_string(&m, string);
  assert(res == 0);
  assert(m.type == type);
  assert(m.server == server);
  assert(m.site == site);
  assert(m.menu == menu);
  if (m.content == NULL) {
    assert(strlen(content) == 0);
  } else {
    assert(m.content != NULL);
    assert(strcmp(m.content, content) == 0);
  }
  message_free(&m);
  log_info("%s test Ok.", test_name);
}

void test_message_from_string_invalid(const char *string, int expected_result,
                                      const char *test_name) {
  message m;
  int res = message_from_string(&m, string);
  if (res != expected_result) {
    log_error("'%s' => %d != %d", string, res, expected_result);
    if (res == 0) {
      char *s = message_format(&m);
      log_error("%s", s);
      free(s);
    }
    exit(EXIT_FAILURE);
  }
  log_info("%s test Ok.", test_name);
}

// Integration tests

void test_integration_response() {
  message request;
  message_from_string(&request, "|D|1478|5236|9512||");
  char *text = message_format(&request);
  log_info("request: '%s'", text);
  free(text);

  message response;
  message_init(&response, 'R', request.server, request.site, request.menu,
               "Response");
  text = message_format(&response);
  log_info("response: '%s'", text);
  free(text);
  log_info("Integration test Ok.");
  message_free(&request);
}

void test_integration_error() {
  message request;
  message_from_string(&request, "|D|1472|5836|9147||");
  char *text = message_format(&request);
  log_info("request: '%s'", text);
  free(text);

  char *error = message_create_error_string(&request, "Error message");
  log_info("error: '%s'", error);
  log_info("Integration test Ok.");
  free(error);
}

// Main function
int main() {
  log_info("Running unit tests");

  test_init();
  test_new();

  test_message_from_string_valid(request, 'D', 1234, 5678, 9012, "", "Request");
  test_message_from_string_valid(response, 'R', 1234, 5678, 9012, "The menu",
                                 "Response");
  test_message_from_string_valid(error, 'E', 1234, 5678, 9012, "Error message",
                                 "Error");
  test_message_from_string_valid(empty_error, 'E', 0, 0, 0, "Error message",
                                 "Empty error");

  test_message_from_string_invalid(invalid, -1, "Invalid");
  test_message_from_string_invalid(wrong_type, -2, "Wrong type");
  test_message_from_string_invalid(wrong_server, -1, "Wrong server");
  test_message_from_string_invalid(short_server, -1, "Short server");
  test_message_from_string_invalid(long_server, -1, "Long server");
  test_message_from_string_invalid(wrong_site, -1, "Wrong site");
  test_message_from_string_invalid(short_site, -1, "Short site");
  test_message_from_string_invalid(long_site, -1, "Long site");
  test_message_from_string_invalid(wrong_menu, -1, "Wrong menu");
  test_message_from_string_invalid(short_menu, -1, "Short menu");
  test_message_from_string_invalid(long_menu, -1, "Long menu");
  test_message_from_string_invalid(empty_response, -1, "Empty response");
  test_message_from_string_invalid(empty_text_error, -1, "Empty text error");
  test_message_from_string_invalid(server_text_error, -1, "Server text error");
  test_message_from_string_invalid(site_text_error, -1, "Site text error");

  test_to_string(request, "Request");
  test_to_string(response, "Response");
  test_to_string(error, "Error");
  test_format();
  test_create_error_string();

  log_info("Running integration tests");

  test_integration_response();
  test_integration_error();

  log_info("All tests passed!");

  return 0;
}
#endif // TEST
