// C++ has no networking package in its standard library, so a TCP server uses
// POSIX sockets (`socket`, `bind`, `listen`, `accept`, `recv`, `send`)—the
// OS primitives that Go's `net.Listen` wraps (or libraries such as Boost.Asio).
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

std::atomic<bool> shutdownRequested{false};

// Read one newline-delimited line, uppercase and trim it, send `"ACK: ...\n"`,
// and close the client descriptor.
void handleConnection(int fd) {
    std::string message;
    char c;
    while (::recv(fd, &c, 1, 0) == 1) {
        if (c == '\n') break;
        message += c;
    }
    for (char& ch : message)
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    size_t b = message.find_first_not_of(" \t\r\n");
    size_t e = message.find_last_not_of(" \t\r\n");
    message = b == std::string::npos ? "" : message.substr(b, e - b + 1);

    std::string response = "ACK: " + message + "\n";
    ::send(fd, response.data(), response.size(), 0);
    ::close(fd);
}

int main(int argc, char** argv) {
    bool selftest = argc > 1 && std::string(argv[1]) == "--selftest";

    // Ignore `SIGPIPE` so writing to a peer that disconnected returns `EPIPE`
    // instead of terminating the process (Go configures this automatically).
    std::signal(SIGPIPE, SIG_IGN);

    // Create a TCP listening socket with `SO_REUSEADDR` (avoiding `TIME_WAIT`
    // bind errors on restart). `--selftest` binds port `0` so the kernel picks
    // a free ephemeral port, queried via `getsockname`.
    int listener = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) { std::perror("socket"); return 1; }
    int one = 1;
    ::setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(selftest ? 0 : 8090);
    for (int tryNo = 1;; ++tryNo) {
        if (::bind(listener, reinterpret_cast<sockaddr*>(&addr), sizeof addr) == 0)
            break;
        if (!selftest || tryNo >= 20) {
            std::perror("bind");
            ::close(listener);
            return 1;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
    }
    ::listen(listener, 16);

    unsigned short port = 8090;
    if (selftest) {
        sockaddr_in got{};
        socklen_t gl = sizeof got;
        if (::getsockname(listener, reinterpret_cast<sockaddr*>(&got), &gl) == 0)
            port = ntohs(got.sin_port);
    }
    std::cout << "TCP server listening on :" << port << std::endl;
    if (!selftest)
        std::cout << "  try: printf 'hello\\n' | nc localhost 8090" << std::endl;

    // Accept incoming connections and spawn a tracked `std::thread` per client
    // so every worker thread can be joined cleanly on shutdown.
    std::atomic<int> served{0};
    std::mutex connMx;
    std::vector<std::thread> conns;
    std::thread acceptor([&] {
        while (!shutdownRequested) {
            int conn = ::accept(listener, nullptr, nullptr);
            if (conn < 0) {
                if (!shutdownRequested) std::perror("accept");
                return;
            }
            std::lock_guard<std::mutex> lk(connMx);
            conns.emplace_back(handleConnection, conn);
            ++served;
        }
    });
    if (!selftest) {
        acceptor.join();
        for (auto& t : conns) t.join();
        return 0;
    }

    // `--selftest` connects over loopback, verifies the `"ACK: HELLO"` reply,
    // and wakes `accept()` cross-platform (`shutdown` for Linux, `close` for
    // macOS) before joining all threads.
    auto cleanup = [&] {
        shutdownRequested = true;
        ::shutdown(listener, SHUT_RDWR);
        ::close(listener);
        if (acceptor.joinable())
            acceptor.join();
        std::lock_guard<std::mutex> lk(connMx);
        for (auto& t : conns) t.join();
    };
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    int client = ::socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(port);
    ::inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);
    if (::connect(client, reinterpret_cast<sockaddr*>(&server), sizeof server) < 0) {
        std::perror("selftest connect");
        ::close(client);
        cleanup();
        return 1;
    }
    const char* msg = "hello\n";
    ::send(client, msg, 6, 0);
    std::string reply;
    char c;
    while (::recv(client, &c, 1, 0) == 1 && c != '\n') reply += c;
    std::cout << "selftest: server replied: " << reply << std::endl;
    ::close(client);
    bool ok = reply == "ACK: HELLO" && served == 1;
    cleanup();
    std::cout << (ok ? "selftest PASS" : "selftest FAIL") << std::endl;
    return ok ? 0 : 1;
}
