#include "socket_utils.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

int setup_server_socket(void) {
  int sockfd;
  struct sockaddr_in servaddr;

  // Create socket file descriptor
  sockfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sockfd == -1) {
    perror("Socket creation failed");
    exit(EXIT_FAILURE);
  }
  printf("Socket successfully created\n");

  // Allow binding the port again while an earlier connection is in
  // TIME_WAIT
  int yes = 1;
  setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);

  // Zero out the server address structure
  bzero(&servaddr, sizeof(servaddr));

  // Assign IP and PORT
  servaddr.sin_family = AF_INET;
  servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
  servaddr.sin_port = htons(PORT);

  // Bind the socket to the address
  if (bind(sockfd, (struct sockaddr *)&servaddr, sizeof(servaddr)) != 0) {
    perror("Socket bind failed");
    close(sockfd);
    exit(EXIT_FAILURE);
  }
  printf("Socket successfully binded\n");

  // Start listening for connections
  if (listen(sockfd, 5) != 0) {
    perror("Listen failed");
    close(sockfd);
    exit(EXIT_FAILURE);
  }
  printf("Server is listening on port %d\n", PORT);

  return sockfd;
}

int read_line(FILE *in, char *buf, size_t size) {
  size_t n = 0;
  int c;
  int cut = 0;

  memset(buf, 0, size);
  while ((c = fgetc(in)) != EOF && c != '\n') {
    // Keep room for the '\n' and the '\0'
    if (n < size - 2)
      buf[n++] = (char)c;
    else
      cut = 1;
  }
  if (c == EOF && n == 0)
    return -1;

  buf[n++] = '\n';
  if (cut)
    fprintf(stderr, "(message cut to %zu characters)\n", size - 2);
  return (int)n;
}

int send_message(int fd, const char *buf) {
  size_t sent = 0;
  while (sent < MAX) {
    ssize_t n = write(fd, buf + sent, MAX - sent);
    if (n < 0) {
      if (errno == EINTR)
        continue;
      return -1;
    }
    sent += (size_t)n;
  }
  return 0;
}

int recv_message(int fd, char *buf) {
  size_t got = 0;
  // TCP may deliver one message in several pieces: read until all MAX
  // bytes are in
  while (got < MAX) {
    ssize_t n = read(fd, buf + got, MAX - got);
    if (n == 0)
      return 0;
    if (n < 0) {
      if (errno == EINTR)
        continue;
      return -1;
    }
    got += (size_t)n;
  }
  buf[MAX - 1] = '\0';
  return 1;
}
