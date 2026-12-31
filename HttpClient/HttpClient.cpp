// The C++ standard library includes no HTTP client or TLS stack; projects bring
// a third-party library such as `cpp-httplib` (header-only, fetched via `make deps`)
// or `libcurl`.
#include <httplib.h>

#include <iostream>
#include <string>

int main() {
    // `cli.Get` returns a result object that converts to `false` on transport
    // errors rather than throwing, similar to Go's `(resp, err)` return.
    httplib::Client cli("http://example.com");
    auto res = cli.Get("/");

    if (!res) {
        // Skip cleanly when running `make test` without internet access; fail
        // on any error past initial TCP connection setup.
        auto err = res.error();
        if (err == httplib::Error::Connection ||
            err == httplib::Error::ConnectionTimeout) {
            std::cout << "SKIP: no route to example.com (offline?)" << std::endl;
            return 0;
        }
        std::cout << "Error: " << httplib::to_string(err) << std::endl;
        return 1;
    }

    std::cout << "Status Code: " << res->status << std::endl;
    if (res->status != 200) {
        std::cout << "FAIL: expected 200" << std::endl;
        return 1;
    }

    std::cout << "Body length: " << res->body.size() << " bytes" << std::endl;

    if (res->has_header("Content-Type"))
        std::cout << "Content-Type: " << res->get_header_value("Content-Type")
                  << std::endl;
}
