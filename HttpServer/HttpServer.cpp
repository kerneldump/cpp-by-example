// C++ has no HTTP server in its standard library, so we use single-header
// `cpp-httplib` (fetched via `make deps`) to mirror Go's `net/http` handlers
// and `http.ListenAndServe`.
#include <httplib.h>

#include <iostream>
#include <string>
#include <thread>

int main(int argc, char* argv[]) {
    bool selftest = argc > 1 && std::string(argv[1]) == "--selftest";

    httplib::Server server;

    // Handlers receive a `const Request&` and populate `Response&`, matching
    // `http.HandleFunc` and `http.ResponseWriter`.
    server.Get("/hello", [](const httplib::Request&, httplib::Response& res) {
        res.set_content("hello\n", "text/plain");
    });

    // Iterate over `req.headers` to echo every incoming request header.
    server.Get("/headers", [](const httplib::Request& req, httplib::Response& res) {
        std::string body;
        for (const auto& h : req.headers)
            body += h.first + ": " + h.second + "\n";
        res.set_content(body, "text/plain");
    });

    // `--selftest` binds an ephemeral loopback port, exercises the routes with
    // `httplib::Client` (similar to `httptest.NewServer`), and exits cleanly.
    if (selftest) {
        int failures = 0;
        auto expect = [&](const char* what, bool ok) {
            std::cout << (ok ? "ok   " : "FAIL ") << what << std::endl;
            if (!ok) ++failures;
        };
        int port = server.bind_to_any_port("127.0.0.1");
        if (port <= 0) {
            std::cerr << "FAIL bind_to_any_port" << std::endl;
            return 1;
        }
        std::thread srv([&] { server.listen_after_bind(); });
        server.wait_until_ready();
        httplib::Client cli("127.0.0.1", port);
        auto rh = cli.Get("/hello");
        expect("/hello -> 200 body `hello\\n`",
               rh && rh->status == 200 && rh->body == "hello\n");
        auto rhdr = cli.Get("/headers");
        expect("/headers -> 200 dumping request headers",
               rhdr && rhdr->status == 200 &&
                   rhdr->body.find("User-Agent") != std::string::npos);
        auto r404 = cli.Get("/nope");
        expect("unknown route -> 404 (Go's mux agrees)",
               r404 && r404->status == 404);
        server.stop();
        srv.join();
        return failures ? 1 : 0;
    }

    // In normal mode (`make run`), `listen` blocks on `127.0.0.1:8090` until
    // interrupted; test with `curl http://localhost:8090/hello`.
    std::cout << "listening on :8090 (make run; Ctrl-C to stop)" << std::endl;
    bool served = server.listen("127.0.0.1", 8090);
    if (!served) {
        std::cerr << "FATAL: bind failed (port 8090 in use?)" << std::endl;
        return 1;
    }
    std::cerr << "server stopped" << std::endl;
    return 0;
}
