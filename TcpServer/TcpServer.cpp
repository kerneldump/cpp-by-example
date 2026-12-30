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
#include <cstdio>
#include <cstring>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <cstdlib>
#include <csignal>

std::atomic<bool> shutdownRequested{false};   // Go: ctx/Close on listener;
                                              // here: flag + accepted thread
void handleConnection(int fd) {               // Go: func handleConnection(conn
    std::string message;                      //  net.Conn) + bufio.Reader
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

    // The line EVERY raw POSIX server needs and Go writes for you:
    // writing to a socket whose peer already closed raises SIGPIPE, whose
    // DEFAULT ACTION KILLS THE PROCESS — a client hanging up mid-request
    // would take down handleConnection (and main) silently. Go ignores
    // SIGPIPE for everything but stdin/stdout/stderr, so conn.Write
    // returns an EPIPE error VALUE instead — "errors are values" again.
    std::signal(SIGPIPE, SIG_IGN);

    int listener = ::socket(AF_INET, SOCK_STREAM, 0);     // net.Listen("tcp",…)
    if (listener < 0) { std::perror("socket"); return 1; }
    int one = 1;                                          // the line Go's
    ::setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);  // Listen
                                             // sets invisibly (TIME_WAIT fix)
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);             // ":8090" → all ifs
    // In --selftest, bind port 0: the OS assigns a free one and we ask
    // which via getsockname below. Go tests do exactly this
    // (net.Listen(":0")) to avoid exactly the collision this avoids:
    // two `make test` runs at once, or this selftest racing HttpServer's
    // (which also uses 8090). Interactive mode keeps the book's :8090.
    addr.sin_port = htons(selftest ? 0 : 8090);
    // bind — with retry in selftest mode: a prior test run's LISTEN
    // socket can linger for a beat (CI flake class; it bit our sweep
    // once). SO_REUSEADDR fixes TIME_WAIT but NOT a still-live
    // competing listener — Go's net.Listen has the same exposure. The
    // production answers: retry+backoff (here), or SO_REUSEPORT.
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
    ::listen(listener, 16);                               // backlog (Go's
                                                          //  Listen default
                                                          //  128 — same idea)
    unsigned short port = 8090;
    if (selftest) {                                       // ask which port
        sockaddr_in got{};                              //  the OS assigned
        socklen_t gl = sizeof got;                      //  (net.Listener.
        if (::getsockname(listener, reinterpret_cast<sockaddr*>(&got), &gl) == 0)
            port = ntohs(got.sin_port);                 //  Addr() port 0 trick)
    }
    std::cout << "TCP server listening on :" << port << std::endl;
    if (!selftest)
        std::cout << "  try: printf 'hello\\n' | nc localhost 8090" << std::endl;

    // Accept loop + `go handleConnection(conn)`: thread-per-connection —
    // the same shape as Go's goroutine-per-conn, with the goroutine's
    // 2KB stack replaced by a thread's megabyte (the "C10K" reason C++
    // servers use epoll/io_uring/thread pools instead of this loop):
    // connections are TRACKED, not fire-and-forget: a detached thread
    // still holding conn fds past main's return is exactly the class of
    // bug TSan flags as use-after-free-ish; Go's runtime keeps the process
    // alive for running goroutines, ~thread does not (joinable → terminate,
    // detached → orphan mid-write). Selftest joins them all.
    std::atomic<int> served{0};
    std::mutex connMx;
    std::vector<std::thread> conns;
    std::thread acceptor([&] {
        while (!shutdownRequested) {
            int conn = ::accept(listener, nullptr, nullptr);   // listener.Accept()
            if (conn < 0) {
                if (!shutdownRequested) std::perror("accept");
                return;
            }
            std::lock_guard<std::mutex> lk(connMx);
            conns.emplace_back(handleConnection, conn);  // go handleConnection
            ++served;                                // join later = WaitGroup
        }                                            //  with wg.Add per conn
    });
    if (!selftest) {
        acceptor.join();
        for (auto& t : conns) t.join();
        return 0;
    }

    // --selftest: connect to ourselves, send "hello\n", expect ACK.
    // EVERY early return here must join the acceptor FIRST: ~thread on a
    // JOINABLE thread calls std::terminate (Abort trap) — the old
    // `return 1` on connect failure crashed the process instead of
    // failing the test. cleanup() does the shutdown handshake once.
    auto cleanup = [&] {
        shutdownRequested = true;
        // Wake accept() CROSS-PLATFORM — you need BOTH calls, which looks
        // redundant and isn't:
        //   Linux:  close() alone does NOT wake a blocked accept() (the
        //           classic POSIX footnote); shutdown() does — KEEP IT.
        //   macOS:  shutdown() on a never-accepted LISTENING socket
        //           returns ENOTCONN and changes nothing; close() is the
        //           wake that works there.
        // Go's listener.Close() papers over exactly this difference.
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
        cleanup();                                  // NOT bare `return 1`:
        return 1;                                   //  that aborts via ~thread
    }
    const char* msg = "hello\n";
    ::send(client, msg, 6, 0);                       // conn.Write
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
