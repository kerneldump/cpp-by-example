// TCP SERVER — the gobyexample "TCP Server" page: net.Listen(":8090"),
// accept loop, `go handleConnection(conn)`, bufio ReadString('\n'),
//ToUpper, "ACK: %s\n" reply.

// No stdlib sockets — the port is raw POSIX (<sys/socket.h>), which is
// what Go's net package wraps. Every OS primitive Go hides reappears:
// socket/bind/listen/accept/recv/send, and the SO_REUSEADDR line Go
// sets for you (without it, restarting within TIME_WAIT = bind fails
// with EADDRINUSE — a bug Go users never see).
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>

#include <cstdlib>

std::atomic<bool> shutdownRequested{false};   // Go: ctx/Close on listener;
                                              // here: flag + accepted thread
void handleConnection(int fd) {               // Go: func handleConnection(conn
    std::string message, line;                //  net.Conn) + bufio.Reader
    char c;
    while (::recv(fd, &c, 1, 0) == 1) {       // ReadString('\n') ported byte
        if (c == '\n') break;                 //  at a time (slow but exact;
        message += c;                         //  production: buffered recv)
    }
    for (char& ch : message)                  // strings.ToUpper(TrimSpace(…))
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    // trim spaces both ends (Go's TrimSpace):
    size_t b = message.find_first_not_of(" \t\r\n");
    size_t e = message.find_last_not_of(" \t\r\n");
    message = b == std::string::npos ? "" : message.substr(b, e - b + 1);

    std::string response = "ACK: " + message + "\n";      // fmt.Sprintf
    ::send(fd, response.data(), response.size(), 0);      // conn.Write
    ::close(fd);                                          // defer conn.Close()
}                                                         //  — RAII would wrap

int main(int argc, char** argv) {
    bool selftest = argc > 1 && std::string(argv[1]) == "--selftest";

    int listener = ::socket(AF_INET, SOCK_STREAM, 0);     // net.Listen("tcp",…)
    if (listener < 0) { std::perror("socket"); return 1; }
    int one = 1;                                          // the line Go's
    ::setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);  // Listen
                                             // sets invisibly (TIME_WAIT fix)
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);             // ":8090" → all ifs
    addr.sin_port = htons(8090);
    // bind — with retry in selftest mode: a prior test run's LISTEN
    // socket can linger for a beat (CI flake class; it bit our sweep
    // once). SO_REUSEADDR fixes TIME_WAIT but NOT a still-live
    // competing listener — Go's net.Listen has the same exposure. The
    // production answers: retry+backoff (here), or SO_REUSEPORT.
    for (int tryNo = 1;; ++tryNo) {
        if (::bind(listener, reinterpret_cast<sockaddr*>(&addr), sizeof addr) == 0)
            break;
        if (!selftest || tryNo >= 10) { std::perror("bind"); return 1; }
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    ::listen(listener, 16);                               // backlog (Go's
                                                          //  Listen default
                                                          //  128 — same idea)
    std::cout << "TCP server listening on :8090" << std::endl;
    if (!selftest)
        std::cout << "  try: printf 'hello\\n' | nc localhost 8090" << std::endl;

    // Accept loop + `go handleConnection(conn)`: thread-per-connection —
    // the same shape as Go's goroutine-per-conn, with the goroutine's
    // 2KB stack replaced by a thread's megabyte (the "C10K" reason C++
    // servers use epoll/io_uring/thread pools instead of this loop):
    std::atomic<int> served{0};
    std::thread acceptor([&] {
        while (!shutdownRequested) {
            int conn = ::accept(listener, nullptr, nullptr);   // listener.Accept()
            if (conn < 0) {
                if (!shutdownRequested) std::perror("accept");
                return;
            }
            std::thread(handleConnection, conn).detach();  // go handleConnection
            ++served;                                // detach() = fire-and-
        }                                            //  forget; join() = WaitGroup
    });
    if (!selftest) { acceptor.join(); return 0; }

    // --selftest: connect to ourselves, send "hello\n", expect ACK:
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    int client = ::socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(8090);
    ::inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);
    if (::connect(client, reinterpret_cast<sockaddr*>(&server), sizeof server) < 0) {
        std::perror("selftest connect"); return 1;
    }
    const char* msg = "hello\n";
    ::send(client, msg, 6, 0);                       // conn.Write
    std::string reply;
    char c;
    while (::recv(client, &c, 1, 0) == 1 && c != '\n') reply += c;
    std::cout << "selftest: server replied: " << reply << std::endl;
    ::close(client);
    bool ok = reply == "ACK: HELLO";
    shutdownRequested = true;                        // listener.Close():
    ::shutdown(listener, SHUT_RDWR);                 // wake the blocked
    ::close(listener);                               //  accept()
    acceptor.join();
    std::cout << (ok ? "selftest PASS" : "selftest FAIL") << std::endl;
    return ok ? 0 : 1;
}
