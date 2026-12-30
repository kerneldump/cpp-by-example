// PANIC — the gobyexample "Panic" page: panic("a problem") in main,
// and (in the same file) panic(err) on a failed Create.

// panic ≈ throw. The differences are what the page is really about:
//   Go: panic unwinds running DEFERS, prints stack + "goroutine" dump,
//       and if nothing recovers → exit status 2.
//   C++: throw unwinds running DESTRUCTORS (same job as defers), and
//        if nothing catches → std::terminate() → abort() (status 134,
//        SIGABRT). No built-in stack trace (backtrace() is a libc
//        extension; C++23 adds std::stacktrace — finally).
#include <iostream>
#include <stdexcept>
#include <string>

// Go:   func check(e error) { if e != nil { panic(e) } }
// `[[noreturn]]` tells the compiler control never resumes after `panic()`.
[[noreturn]] void panic(const std::string& msg) {
    throw std::runtime_error(msg);
}
void createFile(const std::string& path) {
    // Go:   _, err := os.Create(path); if err != nil { panic(err) }
    // Simulate the error path directly (a real create error here would
    // need a read-only /tmp):
    bool failed = (path == "bad-path");
    if (failed) panic("create " + path + ": permission denied");   // panic(err)
    std::cout << "created " << path << " (not reached in this demo)" << std::endl;
}

int main() {
    // GO'S PANIC IS NOT RECOVERABLE-HERE by default — recover() lives in
    // a deferred function (see the Recover topic). The C++ port of
    // "main catches the panic" is a try/catch in main, which is also
    // THE idiom for batch programs: let panics fly, one catcher logs and
    // exits with context.
    try {
        // An uncaught Go `panic("a problem")` prints a stack trace and exits
        // with status 2; here `try`/`catch` intercepts the unwind so `make test`
        // can verify it cleanly. Code after `panic` is unreachable.
        panic("a problem");
        createFile("/tmp/file");
    } catch (const std::runtime_error& e) {
        // The "recovered" print. Note we caught panic() AND would catch
        // createFile's error with the SAME handler — Go needs recover()
        // per deferred frame; C++ catch scopes are lexical (one catch
        // covers the whole try block's call tree).
        std::cout << "[recovered] panic: " << e.what() << std::endl;
    }

    // The philosophy line, one last time (it recurs because it's THE
    // difference): in Go panic is for PROGRAMMER ERRORS (broken
    // invariants); expected failures use error VALUES. In C++,
    // exceptions historically carried BOTH roles — which is why C++
    // code has both "exceptions for exceptional" (the Go-like advice)
    // AND "no exceptions" (embedded) camps. Go settled the argument by
    // fiat; C++ left it to taste.
    //
    // What C++ adds that Go's panic has no answer for:
    //   - noexcept functions: calling-through-there calls terminate
    //     IMMEDIATELY (panic has no such compile-time contract);
    //   - destructors are implicitly noexcept since C++11: throw from
    //     a destructor during unwinding → terminate. Go's defer can
    //     panic freely mid-unwind — C++ says that combination is fatal.
    return 0;
}
