// A line filter reads input from `stdin`, processes each line, and prints the
// result to `stdout` (like `grep` or `sed`). Standard `<iostream>` and
// `std::getline` provide the C++ counterpart to Go's `bufio.Scanner`.
#include <cctype>
#include <iostream>
#include <string>

int main() {
    // `std::getline` reads lines until EOF, where the stream converts to
    // `false`. Cast each `char` to `unsigned char` before calling `std::toupper`
    // so negative signed bytes never trigger undefined behavior.
    std::string line;
    while (std::getline(std::cin, line)) {
        for (char& ch : line)
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        std::cout << line << std::endl;
    }

    // `bad()` checks for unrecoverable I/O errors (analogous to `scanner.Err()`),
    // ignoring normal EOF.
    if (std::cin.bad()) {
        std::cerr << "error: input failure" << std::endl;
        return 1;
    }
}
