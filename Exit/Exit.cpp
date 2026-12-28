// SETTING THE EXIT STATUS — the gobyexample "Exit" page (os.Exit(3)
// vs falling off the end of main).

#include <cstdlib>   // std::exit
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    // Go:   if len(os.Args) > 1 && os.Args[1] == "os.Exit" { os.Exit(3) }
    //       fmt.Println("normal exit")
    if (argc > 1 && std::string(argv[1]) == "os.Exit") {
        // Go's os.Exit(n) sets status n and terminates IMMEDIATELY —
        // deferred calls do NOT run. std::exit(n) has the SAME trap
        // with a bigger surface: it runs static destructors but NOT
        // destructors of stack objects → your scope guards (see Defer)
        // and RAII cleanup silently don't fire.
        //
        // C++ idiom: return a code from main instead of exit() — it
        // unwinds normally, so every destructor/scope guard runs.
        // That IS the "normal exit" path with a nonzero status.
        std::cout << "exiting with status 3" << std::endl;
        std::exit(3);            // os.Exit(3); unreachable code below
    }

    // Go:   (main returns normally) → exit status 0. C++: return 0 —
    // or nothing at all: falling off main's end returns 0 implicitly,
    // the one place C++ lets you omit the return.
    std::cout << "normal exit" << std::endl;
    return 0;

    // Demo:  make run ARGS="os.Exit"   → status 3  (make reports Error 3)
    //        make run                  → status 0
    // Try:   make run ARGS=os.Exit; echo $?   — same as Go's `go run
    // exit.go os.Exit; echo $?`.
    //
    // Third option, for completeness: std::_Exit(n) — kills the process
    // NOW, skips even static destructors. Go has no equivalent because
    // Go programs can only die via os.Exit, return, or panic.
}
