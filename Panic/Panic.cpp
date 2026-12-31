// C++ `throw` plays a role similar to Go's `panic`: it unwinds the stack,
// running local destructors along the way (just as `panic` runs `defer`s).
// If nothing catches the exception, `std::terminate()` aborts the process.
#include <iostream>
#include <stdexcept>
#include <string>

// `[[noreturn]]` tells the compiler that `panic` never returns normally.
[[noreturn]] void panic(const std::string& msg) {
    throw std::runtime_error(msg);
}

void createFile(const std::string& path) {
    if (path == "bad-path")
        panic("create " + path + ": permission denied");
    std::cout << "created " << path << " (not reached in this demo)" << std::endl;
}

int main() {
    // In Go, an unrecovered `panic("a problem")` prints a stack trace and
    // exits with status 2. Here `main` catches the exception so `make test`
    // can verify the unwind cleanly; code after `panic` is never reached.
    try {
        panic("a problem");
        createFile("/tmp/file");
    } catch (const std::runtime_error& e) {
        std::cout << "[recovered] panic: " << e.what() << std::endl;
    }
    return 0;
}
