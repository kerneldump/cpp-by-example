// Our first program prints the classic "hello world" message.

// `#include <iostream>` brings in standard stream I/O (`std::cout`, `std::cin`),
// playing a similar role to `import "fmt"` in Go.
#include <iostream>

// Execution starts in `main()`. Reaching the closing brace implicitly returns
// exit status `0` (non-zero returns behave like `os.Exit(code)`).
int main() {
    // `std::cout << ... << std::endl` writes to stdout and flushes a trailing
    // newline, analogous to `fmt.Println("hello world")`.
    std::cout << "hello world" << std::endl;
}
