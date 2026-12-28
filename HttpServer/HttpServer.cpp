// HTTP SERVER — the gobyexample "HTTP Server" page (http.HandleFunc
// "/hello" + "/headers", http.ListenAndServe(":8090", nil)).

// Same verdict as HttpClient — stdlib has no HTTP, in either direction.
// cpp-httplib (make deps) plays both roles; the same header we used
// for the client serves here.
#include <httplib.h>   // via `make deps`

#include <chrono>
#include <iostream>
#include <string>
#include <thread>

// Go:   func hello(w http.ResponseWriter, req *http.Request) {
//           fmt.Fprintf(w, "hello\n") }
// httplib's handler signature inverts Go's: the RESPONSE is the RETURN
// value (Result) instead of a writer you push into. Fewer ways to
// forget to write; no Flush() to remember either.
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
        std::thread srv([&] { server.listen("127.0.0.1", 8090); });
        std::this_thread::sleep_for(std::chrono::milliseconds(200));  // let it bind
        httplib::Client cli("http://127.0.0.1:8090");
        if (auto r = cli.Get("/hello"))
            std::cout << "selftest /hello -> " << r->status << " " << r->body;
        if (auto r = cli.Get("/headers"))
            std::cout << "selftest /headers -> " << r->status << " (header dump ok)"
                      << std::endl;
        server.stop();
        srv.join();
        return 0;
    }

    // Go:   http.ListenAndServe(":8090", nil)   — BLOCKS serving.
    // listen() likewise blocks until stop()/signal. Try it:
    //   make run                 (then in another terminal:)
    //   curl http://localhost:8090/hello         → hello
    //   curl http://localhost:8090/headers       → the request headers
    // Ctrl-C to stop. (Go's version has the same "run it and curl it"
    // manual — the page says so, and so do we.)
    std::cout << "listening on :8090 (make run; Ctrl-C to stop)" << std::endl;
    server.listen("127.0.0.1", 8090);             // ListenAndServe
    // Go's error return ("FATAL", err) — httplib's listen returns false
    // on bind failure (port in use); real servers should check it:
    std::cerr << "server stopped" << std::endl;
}
