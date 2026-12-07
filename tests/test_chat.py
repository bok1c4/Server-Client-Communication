"""Integration tests: start bin/server and bin/client, type into both
through pipes, and check what each prints. Run with `make test`."""

import os
import subprocess
import time
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BIN = os.path.join(ROOT, "bin")
PORT = 8080


def start(name):
    # stdbuf: the programs print prompts without a newline, and their
    # output must not sit in a buffer if a test has to kill them.
    return subprocess.Popen(
        ["stdbuf", "-o0", os.path.join(BIN, name)],
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    )


def wait_for_listener(port, timeout=5.0):
    """Waits until something listens on port, without connecting (the
    server accepts exactly one client)."""
    deadline = time.time() + timeout
    while time.time() < deadline:
        for table in ("/proc/net/tcp", "/proc/net/tcp6"):
            with open(table) as f:
                for line in f.readlines()[1:]:
                    fields = line.split()
                    if fields[3] == "0A" and fields[1].endswith(":%04X" % port):
                        return
        time.sleep(0.05)
    raise AssertionError("nothing listening on port %d" % port)


def type_line(proc, text):
    proc.stdin.write(text)
    proc.stdin.flush()
    time.sleep(0.2)


def finish(proc, timeout=3.0):
    """Returns (exit status, output). Kills the process if it is still
    running after timeout; the status is then -9."""
    try:
        proc.wait(timeout=timeout)
    except subprocess.TimeoutExpired:
        proc.kill()
        proc.wait()
    return proc.returncode, proc.stdout.read().decode(errors="replace")


class Chat(unittest.TestCase):
    def setUp(self):
        self.server = start("server")
        wait_for_listener(PORT)
        self.client = start("client")
        time.sleep(0.2)

    def tearDown(self):
        for p in (self.client, self.server):
            if p.poll() is None:
                p.kill()
            p.wait()
            for stream in (p.stdin, p.stdout):
                if not stream.closed:
                    stream.close()

    def test_first_exchange(self):
        type_line(self.client, b"hello server\n")
        type_line(self.server, b"hello client\n")
        _, client_out = finish(self.client, timeout=0.5)
        _, server_out = finish(self.server, timeout=0.5)
        self.assertIn("connected to the server", client_out)
        self.assertIn("From client: hello server", server_out)
        self.assertIn("From Server : hello client", client_out)

    def test_whole_conversation_until_exit(self):
        exchanges = [
            (b"hello server\n", b"hello client\n"),
            (b"second\n", b"reply two\n"),
            (b"third\n", b"exit\n"),
        ]
        for to_server, to_client in exchanges:
            type_line(self.client, to_server)
            type_line(self.server, to_client)

        client_status, client_out = finish(self.client)
        server_status, server_out = finish(self.server)

        # Every reply arrives in its own turn, and "exit" ends both.
        self.assertEqual(client_status, 0, client_out)
        self.assertEqual(server_status, 0, server_out)
        for to_server, to_client in exchanges:
            self.assertIn("From client: " + to_server.decode(), server_out)
            self.assertIn("From Server : " + to_client.decode(), client_out)
        self.assertNotIn("From Server : \n", client_out)
        self.assertIn("Client Exit...", client_out)
        self.assertIn("Server Exit...", server_out)

    def test_client_input_ends_without_newline(self):
        # Used to write past the client's buffer until it crashed.
        self.client.stdin.write(b"no newline")
        self.client.stdin.close()
        time.sleep(0.2)
        type_line(self.server, b"got it\n")
        client_status, client_out = finish(self.client)
        self.assertEqual(client_status, 0, client_out)
        self.assertIn("From Server : got it", client_out)
        self.assertIn("End of input, closing.", client_out)
        server_status, server_out = finish(self.server)
        self.assertEqual(server_status, 0, server_out)
        self.assertIn("From client: no newline", server_out)
        self.assertIn("Client closed the connection.", server_out)

    def test_long_line_is_cut_not_overflowed(self):
        type_line(self.client, b"x" * 5000 + b"\n")
        type_line(self.server, b"ok\n")
        self.client.stdin.close()
        client_status, client_out = finish(self.client)
        self.assertEqual(client_status, 0, client_out)
        self.assertIn("message cut to 1022 characters", client_out)
        self.assertIn("From Server : ok", client_out)
        _, server_out = finish(self.server)
        self.assertIn("From client: " + "x" * 1022 + "\n", server_out)
        self.assertNotIn("x" * 1023, server_out)

    def test_server_input_ends(self):
        type_line(self.client, b"anyone there?\n")
        self.server.stdin.close()
        server_status, server_out = finish(self.server)
        self.assertEqual(server_status, 0, server_out)
        self.assertIn("End of input, closing.", server_out)
        client_status, client_out = finish(self.client)
        self.assertEqual(client_status, 0, client_out)
        self.assertIn("Server closed the connection.", client_out)


if __name__ == "__main__":
    unittest.main()
