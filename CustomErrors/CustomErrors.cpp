// In Go, custom errors are types that implement the `Error() string` interface.
// In C++, custom errors subclass `std::exception` (typically `std::runtime_error`),
// letting callers catch specific failure types while inheriting `.what()`.
#include <iostream>
#include <stdexcept>
#include <string>

struct customError : std::runtime_error {
    explicit customError(const std::string& msg) : std::runtime_error(msg) {}
};

int intf(int i) {
    if (i > 10) throw customError("something happened");
    return 1;
}

int main() {
    try {
        std::cout << "not error, returned " << intf(5) << std::endl;
    } catch (const customError& e) {
        std::cout << "unexpected error: " << e.what() << std::endl;
    }

    // Always catch exceptions by `const` reference (`const customError&`) to
    // avoid copying or slicing the exception object.
    try {
        intf(11);
        std::cout << "not error, returned 1" << std::endl;
    } catch (const customError& e) {
        std::cout << "Error: " << e.what() << std::endl;
    }
}
