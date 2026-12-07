#include "./headers/socket/socket_utils.h"
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Takes turns with the client: read its message, then send the line typed
// here. Typing "exit" ends the chat on both sides.
void func(int connfd) {
  char buff[MAX];

  for (;;) {
    // Read message from client
    int r = recv_message(connfd, buff);
    if (r == 0) {
      printf("Client closed the connection.\n");
      break;
    }
    if (r < 0) {
      perror("Read from client failed");
      break;
    }
    printf("From client: %s\t To client: ", buff);

    // Get server response
    if (read_line(stdin, buff, MAX) < 0) {
      printf("\nEnd of input, closing.\n");
      break;
    }

    // Send response to client
    if (send_message(connfd, buff) != 0) {
      perror("Write to client failed");
      break;
    }

    // Exit condition
    if (strncmp("exit", buff, 4) == 0) {
      printf("Server Exit...\n");
      break;
    }
  }
}

int main(void) {
  int sockfd, connfd;
  struct sockaddr_in cli;
  socklen_t len = sizeof(cli);

  // A write to a client that has gone raises SIGPIPE, which would end the
  // program without a message; ignored, write() returns an error instead
  signal(SIGPIPE, SIG_IGN);

  // Setup server socket
  sockfd = setup_server_socket();

  // Accept a client connection
  connfd = accept(sockfd, (struct sockaddr *)&cli, &len);
  if (connfd < 0) {
    perror("Server accept failed");
    close(sockfd);
    return EXIT_FAILURE;
  }
  printf("Server accepted the client\n");

  // Chat function
  func(connfd);

  // Close the socket
  close(connfd);
  close(sockfd);
  return 0;
}
