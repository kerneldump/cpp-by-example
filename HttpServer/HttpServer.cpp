// HTTP SERVER — the gobyexample "HTTP Server" page (http.HandleFunc
// "/hello" + "/headers", http.ListenAndServe(":8090", nil)).

// Same verdict as HttpClient — stdlib has no HTTP, in either direction.
// cpp-httplib (make deps) plays both roles; the same header we used
// for the client serves here.
#include <httplib.h>   // via `make deps`

#include <iostream>
#include <string>
#include <thread>

// Go:   func hello(w http.ResponseWriter, req *http.Request) {
//           fmt.Fprintf(w, "hello\n") }
// httplib keeps Go's PUSH model on the server side: the handler returns
// void and fills httplib::Response& — the same shape as writing into
// http.ResponseWriter, down to res.set_content ≈ fmt.Fprintf(w, …).
// The Result-returning side is the CLIENT (httplib::Client::Get →
// Result, where Go returns (*Response, error)): same two shapes,
// opposite directions.
int main(int argc, char* argv[]) {
    bool selftest = argc > 1 && std::string(argv[1]) == "--selftest";

    httplib::Server server;

    // Go:   http.HandleFunc("/hello", hello)
    // Registering routes is the same shape — path + callable.
    server.Get("/hello", [](const httplib::Request&, httplib::Response& res) {
        res.set_content("hello\n", "text/plain");      // fmt.Fprintf(w, "hello\n")
    });

    // Go:   func headers(w, req) { for name, headers := range req.Header {...} }
    server.Get("/headers", [](const httplib::Request& req, httplib::Response& res) {
        std::string body;
        for (const auto& h : req.headers)              // req.Header is a
            body += h.first + ": " + h.second + "\n";  //   multimap in both
        res.set_content(body, "text/plain");
    });

    if (selftest) {
        // make test hook: serve in a background thread, hit ourselves
        // with the SAME library (httplib::Client), then shut down. In Go
        // you'd do this with httptest.NewServer — no stdlib equivalent,
        // which is its own small tragedy.
        // THE OLD VERSION ASSERTED NOTHING: it printed `if (auto r = ...)`
        // results and returned 0 unconditionally — when the bind failed
        // every Get returned nullopt, BOTH ifs silently skipped, and
        // `make test` went green printing nothing. That is worse than no
        // selftest: it manufactures confidence from absence of output.
        // Real assertions now, exactly like a Go test's want/got:
        int failures = 0;
        auto expect = [&](const char* what, bool ok) {
            std::cout << (ok ? "ok   " : "FAIL ") << what << std::endl;
            if (!ok) ++failures;
        };
        int port = server.bind_to_any_port("127.0.0.1");   // port 0: collision-free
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
        return failures ? 1 : 0;               // make test now FAILS red
    }                                          //  when routes break

    // Go:   http.ListenAndServe(":8090", nil)   — BLOCKS serving.
    // listen() likewise blocks until stop()/signal. Try it:
    //   make run                 (then in another terminal:)
    //   curl http://localhost:8090/hello         → hello
    //   curl http://localhost:8090/headers       → the request headers
    // Ctrl-C to stop. (Go's version has the same "run it and curl it"
    // manual — the page says so, and so do we.)
    std::cout << "listening on :8090 (make run; Ctrl-C to stop)" << std::endl;
    bool served = server.listen("127.0.0.1", 8090);   // ListenAndServe
    if (!served) {
        // Go checks the error return: `err := http.ListenAndServe(...);
        // if err != nil { log.Fatal("FATAL", err) }`. httplib's listen()
        // returns false on bind failure — check it like Go checks err.
        std::cerr << "FATAL: bind failed (port 8090 in use?)" << std::endl;
        return 1;
    }
    std::cerr << "server stopped" << std::endl;
    return 0;
}
