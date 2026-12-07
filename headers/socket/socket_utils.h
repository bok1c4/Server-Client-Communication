#ifndef SOCKET_UTILS_H
#define SOCKET_UTILS_H

#include <netinet/in.h> // For sockaddr_in
#include <stdio.h>      // For FILE
#include <sys/socket.h> // For socket functions
#include <unistd.h>     // For close()

#define PORT 8080 // Server port
#define MAX 1024  // Size of every message on the wire, in bytes

// Creates a TCP socket bound to every IPv4 interface on PORT and listening.
// Exits the program if any step fails.
int setup_server_socket(void);

// Reads one line from `in` into buf (size bytes), ending in "\n" and
// zero-filled after it. A line longer than size - 2 characters is cut and
// the rest of it is discarded, with a note on stderr. A last line without
// a newline gets one. Returns the length, or -1 at end of input.
int read_line(FILE *in, char *buf, size_t size);

// Sends one message: exactly MAX bytes, the text zero-padded. Returns 0,
// or -1 on an error.
int send_message(int fd, const char *buf);

// Receives one message of exactly MAX bytes into buf (MAX bytes), and
// makes sure it ends with '\0'. Returns 1, 0 if the peer closed the
// connection, or -1 on an error.
int recv_message(int fd, char *buf);

#endif
