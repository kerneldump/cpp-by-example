// HTTP CLIENT — making an HTTP GET and reading the response — the
// gobyexample "HTTP Client" page (http.Get, resp.StatusCode, io.ReadAll).

// The stdlib through C++23: NO HTTP. Not even a URL parser. This is
// Go's single biggest developer-experience advantage — a production
// HTTP client in the stdlib — and the reason every C++ project has an
// HTTP dependency. Here it's cpp-httplib (MIT, header-only, `make deps`).
#include <httplib.h>   // cpp-httplib — via `make deps`

#include <iostream>
#include <string>

int main() {
    // Go:   resp, err := http.Get("http://example.com/")
    //       if err != nil { fmt.Println("Error:", err); return }
    // httplib returns a result OBJECT (with operator bool) instead of
    // throwing for connection failures — closer to Go's (resp, err)
    // than exceptions are. Note: no error VALUE though — result.error
    // is an enum (httplib::Error), like std::error_code's cousin.
    httplib::Client cli("http://example.com");

    auto res = cli.Get("/");

    if (!res) {                          // err != nil
        std::cout << "Error: connection failed (is the network up?)"
                  << std::endl;
        return 1;
    }

    // Go:   fmt.Println("Status Code:", resp.StatusCode)
    std::cout << "Status Code: " << res->status << std::endl;    // 200

    // Go:   body, _ := io.ReadAll(resp.Body); fmt.Println("Body length:", len(body))
    std::cout << "Body length: " << res->body.size() << " bytes" << std::endl;

    // Go:   resp.Header.Get("Content-Type")
    if (res->has_header("Content-Type"))
        std::cout << "Content-Type: " << res->get_header_value("Content-Type")
                  << std::endl;

    // HTTPS (the portable pain that explains why "stdlib HTTP" matters):
    // this header-only lib needs OpenSSL for https:// URLs — define
    // CPPHTTPLIB_OPENSSL_SUPPORT and link -lssl -lcrypto, and macOS
    // users need `brew install openssl` first. Go's net/http does TLS
    // out of the box, always. Until C++ gets networking (TS done,
    // std::net still not in), curl-the-library or cpp-httplib+OpenSSL
    // is the price of admission.
    //
    // Make the Go original's point yourself: this file's whole first
    // import line is a git clone away. In Go it's `import "net/http"`.
}
