// Unit tests for the helpers in headers/socket/socket_utils.c.
#include "socket/socket_utils.h"

#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static int failures = 0;

#define CHECK(cond)                                                            \
  do {                                                                         \
    if (!(cond)) {                                                             \
      fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
      failures++;                                                              \
    }                                                                          \
  } while (0)

// A FILE* reading from a fixed string.
static FILE *input(const char *text) {
  return fmemopen((void *)text, strlen(text), "r");
}

static void test_read_line(void) {
  char buf[8]; // room for 6 characters, '\n' and '\0'
  FILE *in = input("hi\n\nabcdefghij\nlast");

  CHECK(read_line(in, buf, sizeof buf) == 3);
  CHECK(strcmp(buf, "hi\n") == 0);
  // The rest of the buffer is zero.
  CHECK(buf[3] == '\0' && buf[7] == '\0');

  // An empty line is a message too.
  CHECK(read_line(in, buf, sizeof buf) == 1);
  CHECK(strcmp(buf, "\n") == 0);

  // Too long: cut to 6 characters, and the rest of the line is dropped
  // instead of becoming the next message.
  CHECK(read_line(in, buf, sizeof buf) == 7);
  CHECK(strcmp(buf, "abcdef\n") == 0);

  // A last line without a newline gets one.
  CHECK(read_line(in, buf, sizeof buf) == 5);
  CHECK(strcmp(buf, "last\n") == 0);

  // End of input.
  CHECK(read_line(in, buf, sizeof buf) == -1);
  fclose(in);

  // Empty input.
  in = input("");
  CHECK(read_line(in, buf, sizeof buf) == -1);
  fclose(in);
}

static void test_messages(void) {
  int sv[2];
  char out[MAX], in[MAX];

  CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);

  memset(out, 0, sizeof out);
  strcpy(out, "hello\n");
  CHECK(send_message(sv[0], out) == 0);
  CHECK(send_message(sv[0], out) == 0);

  // Each message is exactly MAX bytes, so two arrive as two.
  CHECK(recv_message(sv[1], in) == 1);
  CHECK(strcmp(in, "hello\n") == 0);
  CHECK(recv_message(sv[1], in) == 1);
  CHECK(strcmp(in, "hello\n") == 0);

  // A message delivered in pieces is put back together.
  CHECK(write(sv[0], out, 10) == 10);
  CHECK(write(sv[0], out + 10, MAX - 10) == MAX - 10);
  CHECK(recv_message(sv[1], in) == 1);
  CHECK(strcmp(in, "hello\n") == 0);

  // A peer that sends no terminator still gives a terminated string.
  memset(out, 'x', sizeof out);
  CHECK(send_message(sv[0], out) == 0);
  CHECK(recv_message(sv[1], in) == 1);
  CHECK(in[MAX - 1] == '\0');
  CHECK(strlen(in) == MAX - 1);

  // The peer closed: 0, also in the middle of a message.
  CHECK(write(sv[0], out, 5) == 5);
  close(sv[0]);
  CHECK(recv_message(sv[1], in) == 0);
  close(sv[1]);
}

int main(void) {
  test_read_line();
  test_messages();
  if (failures == 0) {
    printf("all checks passed\n");
    return 0;
  }
  fprintf(stderr, "%d check(s) failed\n", failures);
  return 1;
}
