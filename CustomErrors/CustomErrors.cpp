// This example shows CUSTOM ERRORS — the gobyexample "Custom Errors"
// page (a customError type implementing Go's error interface).

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

// Go:   type customError struct { message string }
//       func (e *customError) Error() string { return e.message }
// Go's error is an INTERFACE — any type with an Error() string method
// satisfies it implicitly. C++'s answer: subclass an exception type.
// std::runtime_error already HAS the Error() method (what()) — so a
// custom error in C++ is usually a one-liner that just names itself.
// The NAME is the value: callers catch the type they expect, which is
// stronger than Go's `err != nil` (which can't say WHICH error).
struct customError : std::runtime_error {
    explicit customError(const std::string& msg) : std::runtime_error(msg) {}
};

// Go:   func intf(i int) error { if i > 10 { return &customError{"something happened"} }
//                               return nil }
// Go signals "no error" with a nil interface; C++ has no nil-exception.
// Two idioms: (a) throw/no-throw — the absence of an exception IS nil;
// (b) std::optional/expected for "return a value or an error". This
// port uses (a): it's the closest match to the Go example's shape.
int intf(int i) {
    if (i > 10) throw customError("something happened");
    return 1;  // Go's happy path returned nothing; we return a value
}

int main() {
    // Go:   if err := intf(5); err != nil { ... } else { "not error, returned 1" }
    try {
        std::cout << "not error, returned " << intf(5) << std::endl;
    } catch (const customError& e) {
        std::cout << "unexpected error: " << e.what() << std::endl;
    }

    // Go:   if err := intf(11); err != nil { fmt.Println("Error:", err) }
    try {
        intf(11);
        std::cout << "not error, returned 1" << std::endl;   // unreachable here
    } catch (const customError& e) {
        // err.Error() == e.what(); catching by const& is THE idiom —
        // catch BY VALUE slices the object (the C++ "solved" bug that
        // has no Go analogue).
        std::cout << "Error: " << e.what() << std::endl;
    }

    // Go error philosophy in one line: errors are VALUES you pass up
    // explicitly; C++ exceptions UNWIND THE STACK to the nearest
    // matching catch — closer to panic/recover. Next time you write
    // `if err != nil` five times, remember: five catches deep is a
    // design smell in C++, and std::expected<T, E> (C++23) is where
    // the language is going to get Go's explicitness back.
}
