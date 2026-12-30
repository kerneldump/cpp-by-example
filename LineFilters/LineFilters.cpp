// LINE FILTERS — read stdin, transform each line, write stdout — the
// gobyexample "Line Filters" page (bufio.Scanner + strings.ToUpper).

// The stdlib has this one (unlike most Go stdlib wins): <iostream>
// streams ARE os.Stdin/Stdout. What's missing is the CONVENIENCE layer:
// bufio.Scanner is two stdlib pieces fused (getline + the loop).
#include <cctype>
#include <iostream>
#include <string>

int main() {
    // Go:   scanner := bufio.NewScanner(os.Stdin); for scanner.Scan() { ... }
    // C++:  std::getline(std::cin, line) in a loop — THE idiom, and
    // note getline returns the stream, which converts to bool=false at
    // EOF: the loop condition IS scanner.Scan()'s answer.
    std::string line;
    while (std::getline(std::cin, line)) {
        // Go:   strings.ToUpper(scanner.Text())
        // C++'s strings are <string>, but there's no ToUpper METHOD —
        // the transformation is <algorithm> transform + <cctype> toupper
        // (and toupper takes/returns int, not char — char → int → char
        // casts, a C inheritance everyone curses once).
        std::string out = line;
        for (char& ch : out)
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        // (the unsigned char cast is required by the standard: toupper
        //  with a negative char is UB — signedness of char is
        //  implementation-defined, a C wart Go never inherited.)
        std::cout << out << std::endl;    // Go: fmt.Println(ucl)
    }

    // Go:   if err := scanner.Err(); err != nil { os.Exit(1) }
    // C++ streams accumulate error FLAGS instead of returning errors:
    if (std::cin.bad()) {                 // badbit = unrecoverable (Scan's err)
        std::cerr << "error: input failure" << std::endl;   // Fprintln(os.Stderr,...)
        return 1;                         // os.Exit(1)
    }
    // eofbit/failbit are the recoverable ones (clean EOF = normal here,
    // so we don't flag it) — stream error state is the part of Go's
    // err != nil that C++ handles via a hidden per-stream flag instead.

    // Run it like the Go page:  echo 'hello\nworld' | ./LineFilters
    //                        or make test (the Makefile pipes a sample)
    // Real-world C++ line tools reach for std::string_view + std::span
    // to avoid the per-line string copies this simple port makes.
}
