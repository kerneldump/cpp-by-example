// ERRORS — creating and inspecting error VALUES — the gobyexample
// "Errors" page (errors.New, Error(), errors.Is/As on custom types).

// The C++ translation of Go's error discipline is awkward ON PURPOSE:
// it's worth FEELING the difference, because it decides how you
// design APIs. Go: error is a value. C++17's native error mechanism is
// EXCEPTIONS (stack unwinding), and <system_error>'s std::error_code
// is the "error value" cousin for OS-style codes.
#include <exception>
#include <iostream>
#include <stdexcept>   // std::runtime_error — the errors.New equivalent
#include <string>

// Go:   type customError struct { msg string }
//       func (e *customError) Error() string { return e.msg }
// Same port as CustomErrors: subclass runtime_error; the TYPE is what
// errors.Is/As keys on.
struct customError : std::runtime_error {
    explicit customError(const std::string& msg) : std::runtime_error(msg) {}
};

// Go:   func do() error { ... return errors.New("severe") }
void doWork(bool fail) {
    if (fail) throw customError("severe");   // errors.New + return err
    // "return nil" is just: return normally. NO EXCEPTION == NO ERROR.
}

int main() {
    // Go:   err := errors.New("warn")
    //       fmt.Print(err)          — prints "warn" (Stringer via Error())
    std::runtime_error err("warn");
    std::cout << err.what() << std::endl;    // err.Error() == what()

    // Go:   if err != nil { fmt.Println("[expected] got an error") }
    // There is no "if err != nil" for a value you constructed yourself —
    // in C++ the check happens at the THROW site (only throw on error).
    doWork(false);
    std::cout << "not expected: no error" << std::endl;

    // Go:   err = do();  if err != nil { fmt.Println("[expected]", err) }
    try {
        doWork(true);
    } catch (const customError& e) {
        // errors.Is(err, target): Go compares VALUES; the C++ analogue
        // is "caught the type I expected". For same-type-different-code
        // errors, compare .what() the way Go compares sentinel errors.
        std::cout << "[expected] got an error: " << e.what() << std::endl;
    }

    // errors.As(err, &customErr) — the TYPE ASSERTION — is exactly
    // catching the concrete subclass:
    try {
        throw customError("as-test");
    } catch (const customError& e) {
        std::cout << "[errors.As] customError with msg: " << e.what() << std::endl;
    } catch (const std::exception&) {
        // Go: if !errors.As(...) → it was some other error. The catch-all
        // is the base class: std::exception ≈ the error INTERFACE itself.
        std::cout << "[errors.As] it was a different error" << std::endl;
    }

    // Missing from this port, present in Go: error WRAPPING
    // (fmt.Errorf("%w")), errors.Is across a wrap chain, and sentinel
    // errors as package vars. C++ has had the closest thing since C++11
    // (not C++23!): std::nested_exception + std::throw_with_nested —
    // but it does NOT chain what() for you: the outer what() stays
    // alone, and walking the chain means calling
    // std::get_nested_exception and printing each link yourself. Go's
    // %w/%v machinery does that walk automatically; C++ hands you the
    // raw material.
}
