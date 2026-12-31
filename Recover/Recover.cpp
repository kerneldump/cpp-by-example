// Go's `recover` stops a `panic` inside a `defer` function. In C++, destructors
// are `noexcept` by default and cannot swallow an in-flight exception during
// stack unwinding, so the idiomatic equivalent wraps the protected region in a
// `try` / `catch` helper.
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

// `withRecover` runs `body` and passes any thrown exception (`std::exception_ptr`)
// to `handle`, mirroring `defer func() { if r := recover(); r != nil { ... } }()`.
template <typename Body, typename Handler>
void withRecover(Body body, Handler handle) {
    try {
        body();
    } catch (...) {
        handle(std::current_exception());
    }
}

// This function throws to simulate `panic("a problem")`.
[[noreturn]] void mayPanic() {
    throw std::runtime_error("a problem");
}

int main() {
    // When `mayPanic` throws, unwinding stops at `withRecover`, `handle` runs,
    // and execution resumes cleanly after the protected block.
    withRecover(
        mayPanic,
        [](std::exception_ptr r) {
            try {
                std::rethrow_exception(r);
            } catch (const std::exception& e) {
                std::cout << "Recovered. Error:\n " << e.what() << std::endl;
            }
        });

    // If `body` completes normally, `handle` is never called — matching
    // `recover() == nil` when no panic occurred.
    withRecover(
        [] { std::cout << "(no panic ran, handle silent)\n"; },
        [](std::exception_ptr) { std::cout << "SHOULD NOT PRINT\n"; });
}
