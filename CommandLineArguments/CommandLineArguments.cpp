// This example reads command-line arguments — the gobyexample
// "Command-line Arguments" page. Go uses os.Args; C uses argc/argv,
// which C++ inherits unchanged (it comes from main's signature).

#include <iostream>
#include <string>
#include <vector>

// The two-parameter main() is the C entry point:
//   argc = argument count (ALWAYS >= 1: the program name itself)
//   argv = array of C strings; argv[0] is the program name
// Go's os.Args is the same list, but WITHOUT any "you must skip [0]"
// rule in your head — os.Args[0] is the program too, so the indices
// actually match os.Args exactly.
int main(int argc, char* argv[]) {

    // Go:   fmt.Println(os.Args[1:])
    // Wrap the raw C array in a vector<string> for Go-like ergonomics
    // (range, .size(), +). {argv+1, argv+argc} = os.Args[1:].
    std::vector<std::string> args(argv + 1, argv + argc);

    std::cout << "number of arguments: " << args.size() << std::endl;

    for (const auto& a : args) std::cout << a << std::endl;

    // Go:   if os.Args[1] == "foo" { ... }
    // DANGER: os.Args[1] panics if missing (index out of range);
    // argv[1] past argc is UNDEFINED BEHAVIOR — no panic, just garbage
    // or a crash. Always check argc first, as here.
    if (args.size() >= 1 && args[0] == "foo") {
        std::cout << "Doing bar" << std::endl;
    } else {
        std::cout << "Not doing bar" << std::endl;
    }

    // Try it (Makefile's `run` target forwards ARGS — see cpp/README.md):
    //   make run ARGS="x y foo"
    //   make run                      (prints "Not doing bar")
}
