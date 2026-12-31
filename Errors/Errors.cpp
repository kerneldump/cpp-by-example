// Go communicates errors as explicit return values (`error`), whereas C++17
// primarily uses exceptions (`<stdexcept>`) alongside `std::error_code` for
// low-level OS interfaces (and `std::expected` in C++23).
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

// Subclassing `std::runtime_error` creates a distinct exception type that
// callers can match in `catch` clauses, analogous to `errors.As`.
struct customError : std::runtime_error {
    explicit customError(const std::string& msg) : std::runtime_error(msg) {}
};

void doWork(bool fail) {
    if (fail) throw customError("severe");
}

int main() {
    // `std::runtime_error` is the standard string-backed exception (`errors.New`),
    // and `.what()` corresponds to `err.Error()`.
    std::runtime_error err("warn");
    std::cout << err.what() << std::endl;

    doWork(false);
    std::cout << "not expected: no error" << std::endl;

    try {
        doWork(true);
    } catch (const customError& e) {
        std::cout << "[expected] got an error: " << e.what() << std::endl;
    }

    // Ordered `catch` clauses test specific exception subclasses before falling
    // back to the base `std::exception` interface.
    try {
        throw customError("as-test");
    } catch (const customError& e) {
        std::cout << "[errors.As] customError with msg: " << e.what() << std::endl;
    } catch (const std::exception&) {
        std::cout << "[errors.As] it was a different error" << std::endl;
    }
}
