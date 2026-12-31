// Use `std::exit` (`<cstdlib>`) to terminate immediately with a given status
// code, analogous to Go's `os.Exit`.
#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    // Just as `os.Exit` skips `defer` functions, `std::exit` skips destructors
    // of stack-allocated local objects. Returning a non-zero status from `main`
    // unwinds normally so RAII cleanup still runs.
    if (argc > 1 && std::string(argv[1]) == "os.Exit") {
        std::cout << "exiting with status 3" << std::endl;
        std::exit(3);
    }

    std::cout << "normal exit" << std::endl;
    return 0;
}
