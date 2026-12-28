// This "hello world" program is the classic first example in most
// programming books. Print a message and exit.

// `#include` is roughly Go's `import`, but it's textual: the compiler
// pastes the contents of the named file in here before compiling.
// <iostream> declares the standard input/output stream objects
// (std::cout, std::cin, ...). Think of it as importing "fmt".
#include <iostream>

// Every C++ program starts executing at main(). Unlike Go's main(),
// it returns an int: 0 means success, non-zero means failure
// (like os.Exit's argument, but returned instead of called).
// Reaching the end of main() implicitly returns 0, so we can omit
// `return 0;` — same "falling off the end is fine" feeling as Go.
int main() {

    // std::cout is the standard output stream — Go's os.Stdout, but
    // you "push" data into it with the << operator (stream insertion)
    // instead of calling a function. This line is Go's:
    //     fmt.Println("hello world")
    //
    // std::endl flushes the buffer and writes a newline, like Println's
    // trailing \n. (A plain "\n" also works and skips the flush.)
    std::cout << "hello world" << std::endl;

    // No explicit return needed: falling off the end of main() returns 0.
}
