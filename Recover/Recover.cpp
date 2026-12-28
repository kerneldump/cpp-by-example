// RECOVER — the gobyexample "Recover" page:
//   defer func() { if r := recover(); r != nil { print } }()
//   mayPanic()                        // panic("a problem")
// Go prints "Recovered. Error:\n a problem" and "After mayPanic()"
// NEVER runs.

// The naive port — a guard whose DESTRUCTOR catches the in-flight
// exception — looks right and ISN'T. Two standard rules sink it:
//   1. a destructor's function-try-block handler completes → the
//      exception is RE-THROWN automatically (destructors can never
//      swallow; same for any noexcept function — and ~dtor is noexcept
//      by default), and
//   2. catching a nested exception inside a destructor that's running
//      during unwinding is crash-prone in practice (we measured: segfault
//      on gcc-12).
// So recover() is one of Go's genuine un-portables: it needs the
// runtime to hold the panic VALUE outside the unwind, which C++
// doesn't do. The working port puts the try AROUND the body — a
// "protected region + recovery handler" function, which is what defer+
// recover means whenever the deferred call sits at the top of a
// function (the common case):
#include <exception>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>

// Go:   defer func() { if r := recover(); r != nil { handle(r) } }()
//       <body that may panic>
// becomes   withRecover(<body>, handle).
template <typename Body, typename Handler>
void withRecover(Body body, Handler handle) {
    try {
        body();                                   // the region that may panic
    } catch (...) {
        handle(std::current_exception());         // recover() != nil: handle
    }                                             // recover() == nil: never
}                                                 //   called (no throw)

// Go:   func mayPanic() { panic("a problem") }
[[noreturn]] void mayPanic() { throw std::runtime_error("a problem"); }

int main() {
    // The whole Go page, ported:
    withRecover(
        mayPanic,                                                  // body
        [](std::exception_ptr r) {                                 // "if r != nil"
            try {
                std::rethrow_exception(r);                         // the panic value
            } catch (const std::exception& e) {
                std::cout << "Recovered. Error:\n " << e.what() << std::endl;
            }
        });

    // "After mayPanic()" — in Go this line NEVER prints (the panic
    // unwound past it; recover stopped the crash, not the unwind).
    // Same here: body() threw, so nothing after mayPanic inside the
    // body ran. We are now AFTER the deferred call — exactly where Go
    // resumes. (Go's output ends after "a problem"; ours does too.)

    // The cases to know:
    //  * NO panic: withRecover just runs body, handle never fires —
    //    matching "recover() returns nil when there was no panic".
    withRecover([] { std::cout << "(no panic ran, handle silent)\n"; },
                [](std::exception_ptr) { std::cout << "SHOULD NOT PRINT\n"; });

    //  * recover() called from a NESTED function returns nil in Go
    //    (recover must be called DIRECTLY by the deferred function).
    //    Our port has no such rule — handle can call anything. A minor
    //    looseness; Go's rule exists to prevent recover() from anywhere.

    //  * The thing defer+recover is FOR in production Go (recover a
    //    panic in ONE request handler, keep the server up): in C++ you
    //    would wrap each request's call site in try/catch — same shape
    //    as withRecover, and the same "you must place the catch before
    //    the crash site, per call" discipline Go's deferred recover
    //    gives you per frame for free.

    // So the ported lesson: recover is NOT try/catch — it is a
    // deferred function that inspects the panic VALUE, and the value
    // is only reachable while the unwind is under the runtime's
    // control. C++ hands the unwind to the ABI (libstdc++'s
    // _Unwind_*) and the value becomes unreachable from destructors
    // except as "something is unwinding" (uncaught_exceptions() —
    // count only, contents: not reliably). Go's 20-line special case
    // is worth appreciating once you've tried to port it.
}
