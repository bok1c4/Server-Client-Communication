# Server-Client-Communication

A server and a client in C taking turns over one TCP socket: step one of a plan to message across networks.

`systems` · `C` `TCP` · [![ci](https://github.com/bok1c4/Server-Client-Communication/actions/workflows/ci.yml/badge.svg)](https://github.com/bok1c4/Server-Client-Communication/actions/workflows/ci.yml) · [bok1c4.com](https://bok1c4.com/#work)

## What it is

Server-Client-Communication is a text chat between two programs in C over a TCP socket: a server and a client that take turns sending one line each, until the server types `exit`. It is the first step of a plan written in [notes.md](notes.md): messages and then files between two machines on the same network, and later across networks (port forwarding, dynamic DNS, NAT traversal, TLS). Only the first part of the first step is built: text messages, with the client connecting to the server on the same machine (`127.0.0.1`). File transfer, more than one client, encryption and anything across networks are not built.

## How it works

### Components

```mermaid
flowchart LR
  subgraph S["bin/server"]
    SM["server.c: accept one client, then func() takes turns"]
  end
  subgraph C["bin/client"]
    CM["client.c: connect to 127.0.0.1:8080, then func() takes turns"]
  end
  U["headers/socket/socket_utils.c: setup_server_socket, read_line, send_message, recv_message"]
  KS(["keyboard"])
  KC(["keyboard"])

  KC --> CM
  KS --> SM
  CM -- "1024-byte messages over TCP :8080" --> SM
  SM -- "1024-byte messages" --> CM
  SM -.-> U
  CM -.-> U
```

| File | What it does |
|---|---|
| `server.c` | Opens the listening socket, accepts one client, then loops: receive a message, print it, read a line from the keyboard, send it. Ends when it sends `exit`, when the client closes, or when its own input ends. |
| `client.c` | Connects to `127.0.0.1:8080`, then loops: read a line from the keyboard, send it, receive the answer, print it. Ends when the answer starts with `exit`, when the server closes, or when its own input ends. |
| `headers/socket/socket_utils.h` | `PORT` (8080) and `MAX` (1024, the size of every message), and the helpers both programs share. |
| `headers/socket/socket_utils.c` | `setup_server_socket` (socket, `SO_REUSEADDR`, bind to every IPv4 interface on 8080, listen), `read_line` (one line from the keyboard, at most 1022 characters plus the newline), `send_message` and `recv_message` (exactly 1024 bytes each way). |

### A conversation

```mermaid
sequenceDiagram
  participant CU as Client user
  participant C as bin/client
  participant S as bin/server
  participant SU as Server user
  C->>S: connect to 127.0.0.1:8080
  S->>S: accept
  CU->>C: types "hello"
  C->>S: 1024 bytes: "hello\n" then zeros
  S->>SU: prints "From client: hello"
  SU->>S: types "hi"
  S->>C: 1024 bytes: "hi\n" then zeros
  C->>CU: prints "From Server : hi"
  CU->>C: types "bye"
  C->>S: "bye\n"
  SU->>S: types "exit"
  S->>C: "exit\n"
  S->>S: prints "Server Exit...", closes
  C->>C: prints "Client Exit...", closes
```

Every message is one block of exactly 1024 bytes: the typed line, its newline, then zeros. `recv_message` keeps reading until all 1024 bytes are in, because TCP may deliver a block in pieces, and `send_message` keeps writing until all are out.

## Design decisions

Points marked *(inferred)* are my reading of the code and are not stated in the repository.

- **Fixed-size messages.** Every message is 1024 bytes, so the receiver knows where one ends without a length field or a delimiter. The cost is 1024 bytes on the wire for every message, however short, and a limit of 1022 characters per line.
- **Strict turns.** The client speaks first and then each side waits for the other. With one thread and blocking calls on each side, nothing else is needed. *(Inferred: it keeps the first version small; `notes.md` plans threads or `select()`/`epoll` for several clients.)*
- **The server ends the chat.** Only the server's `exit` ends both programs; a client that types `exit` sends it as a normal message.
- **The other side leaving is a normal end.** A closed connection or the end of a program's own input ends it with a message and exit status 0. Both ignore SIGPIPE, so writing to a closed socket is an error to report, not a signal that kills the program.
- **Long lines are cut, not carried over.** A line longer than 1022 characters is cut, with a note, and the rest of it is dropped, so it cannot turn into the next turn's message.
- **IPv4 and the loopback address.** The server binds every IPv4 interface; the client's address is fixed at `127.0.0.1` in `client.c`, so both run on one machine.
- **One set of constants.** `PORT` and `MAX` are defined once, in `socket_utils.h`, and both programs include it.

## Running it

You need a C compiler (the Makefile uses `clang`), `make`, and Python 3 for the tests.

```bash
make
```

Start the server in one terminal:

```bash
./bin/server
```

and the client in another:

```bash
./bin/client
```

Type a line in the client, then the answer in the server, and so on. Type `exit` in the server to end both. Use `make CC=gcc` to build with gcc.

Tests, as CI runs them (`.github/workflows/ci.yml`):

```bash
make test
```

```bash
make test-sanitize
```

`make test` runs the unit tests in `tests/test_socket_utils.c`, then `tests/test_chat.py`, which starts both programs and types into them through pipes. The chat tests read `/proc/net/tcp` and use `stdbuf`, so they run on Linux. `make test-sanitize` runs everything again with AddressSanitizer and UBSan.

## Scaling and next steps

Everything here is a proposal; none of it is built. The repository holds no load measurements, so the limits are read from the code.

### Limits visible in the code

| Where | What limits it | Proposed step |
|---|---|---|
| One client | The server accepts one client and exits when the chat ends. | Loop on `accept`, then serve several clients with a thread each or with `poll()`, as `notes.md` plans. |
| Strict turns | Neither side can send twice in a row, and each waits for the other's keyboard. | Wait on the keyboard and the socket at once (`poll()` on both descriptors), so either side can write at any time. |
| Message size | Every message costs 1024 bytes and holds at most 1022 characters. | A length prefix before each message: short messages stay short, and long ones (and files) can be sent in chunks. |
| Address | The client always connects to `127.0.0.1:8080`. | Host and port as arguments, resolved with `getaddrinfo`, which also brings IPv6. |
| Plain text | Anyone on the path can read and change the messages. | TLS with OpenSSL, as `notes.md` plans. |

### Next steps from notes.md

- Two machines on the same network, then file transfer.
- Then across networks: a public server or port forwarding first, NAT traversal later.
