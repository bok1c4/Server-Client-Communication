#include "./headers/socket/socket_utils.h"
#include <arpa/inet.h> // inet_addr()
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h> // bzero()

// Takes turns with the server: send the line typed here, then read its
// answer. The chat ends when the server answers "exit".
void func(int sockfd) {
  char buff[MAX];

  for (;;) {
    printf("Enter the string : ");
    if (read_line(stdin, buff, MAX) < 0) {
      printf("\nEnd of input, closing.\n");
      break;
    }
    if (send_message(sockfd, buff) != 0) {
      perror("Write to server failed");
      break;
    }

    int r = recv_message(sockfd, buff);
    if (r == 0) {
      printf("Server closed the connection.\n");
      break;
    }
    if (r < 0) {
      perror("Read from server failed");
      break;
    }
    printf("From Server : %s", buff);
    if ((strncmp(buff, "exit", 4)) == 0) {
      printf("Client Exit...\n");
      break;
    }
  }
}

int main(void) {
  int sockfd;
  struct sockaddr_in servaddr;

  // A write to a server that has gone raises SIGPIPE, which would end the
  // program without a message; ignored, write() returns an error instead
  signal(SIGPIPE, SIG_IGN);

  // socket create and verification
  sockfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sockfd == -1) {
    printf("socket creation failed...\n");
    exit(EXIT_FAILURE);
  } else
    printf("Socket successfully created..\n");
  bzero(&servaddr, sizeof(servaddr));

  // assign IP, PORT
  servaddr.sin_family = AF_INET;
  servaddr.sin_addr.s_addr = inet_addr("127.0.0.1");
  servaddr.sin_port = htons(PORT);

  // connect the client socket to server socket
  if (connect(sockfd, (struct sockaddr *)&servaddr, sizeof(servaddr)) != 0) {
    printf("connection with the server failed...\n");
    close(sockfd);
    exit(EXIT_FAILURE);
  } else
    printf("connected to the server..\n");

  // function for chat
  func(sockfd);

  // close the socket
  close(sockfd);
  return 0;
}
