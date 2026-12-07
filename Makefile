CC = clang
CFLAGS = -Wall -Wextra -g -Iheaders
SRCS = server.c client.c headers/socket/socket_utils.c
OBJS = $(SRCS:.c=.o)
BIN_DIR = bin
TARGETS = $(BIN_DIR)/server $(BIN_DIR)/client

.PHONY: all clean debug build test test-sanitize

# The first rule is what a plain `make` builds
all: $(TARGETS)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(BIN_DIR)/server: server.o headers/socket/socket_utils.o | $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $^

$(BIN_DIR)/client: client.o headers/socket/socket_utils.o | $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $^

# Every object depends on the shared header
$(OBJS): headers/socket/socket_utils.h

build: all

clean:
	rm -f $(OBJS) $(TARGETS)
	rm -rf $(BIN_DIR)

debug: build
	echo "Server and client built with debug symbols."

$(BIN_DIR)/test_socket_utils: tests/test_socket_utils.c headers/socket/socket_utils.o | $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $^

# Unit tests for the shared helpers, then both programs started and typed
# into through pipes (Python 3, standard library only).
test: all $(BIN_DIR)/test_socket_utils
	$(BIN_DIR)/test_socket_utils
	python3 tests/test_chat.py -v

# The same tests with AddressSanitizer and UBSan. The chat test starts the
# programs through stdbuf, which preloads a library ahead of the ASan
# runtime; verify_asan_link_order=0 lets ASan run anyway.
test-sanitize: clean
	ASAN_OPTIONS=verify_asan_link_order=0 $(MAKE) CFLAGS="$(CFLAGS) -fsanitize=address,undefined -fno-omit-frame-pointer" test
