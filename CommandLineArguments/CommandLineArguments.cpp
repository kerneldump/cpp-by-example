// Command-line arguments are passed to `main(int argc, char* argv[])`, the C
// entry point equivalent to Go's `os.Args`. `argv[0]` is always the program
// name.
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    // Copy `argv[1..argc)` into a `std::vector<std::string>` (`os.Args[1:]`).
    std::vector<std::string> args(argv + 1, argv + argc);

    std::cout << "number of arguments: " << args.size() << std::endl;
    for (const auto& a : args) std::cout << a << std::endl;

    // Reading `argv` past `argc` is undefined behavior (rather than a Go slice
    // bounds panic), so check `args.size()` before indexing.
    if (!args.empty() && args[0] == "foo") {
        std::cout << "Doing bar" << std::endl;
    } else {
        std::cout << "Not doing bar" << std::endl;
    }
}
