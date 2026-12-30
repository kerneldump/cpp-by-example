// This example shows closures — functions that remember the variables
// from where they were created. The gobyexample "Closures" page.
//
// Go closures capture free variables automatically. C++ lambdas must
// DECLARE their captures in the [...] bracket; getting that bracket
// right is the whole topic.

#include <functional>
#include <iostream>
#include <memory>

// Go:   func intCounter() func() int {
// Go returns a function; C++ returns any callable as a std::function
// (a type-erased callable — think `func() int` as a first-class type).
std::function<int()> intCounter() {
    int i = 0;                    // captured by the lambda below
    return [i]() mutable {        // `[i]` = capture a COPY of i.
        return ++i;               // `mutable` lets the lambda modify its OWN
    };                            // copy — each closure keeps its own counter.
                                  // NOTE the Go difference: Go captures the
                                  // VARIABLE; C++ by-value captures its VALUE.
                                  // See nextIdMaker below for Go-exact sharing.
}

// Go-exact SHARING: Go's closure captures the VARIABLE i — and the GC
// ESCAPES it to the heap automatically (escape analysis), so it
// outlives the enclosing function:
//   func() int { i := 0; return func() int { i++; return i } }
// C++ cannot return a reference to a local — that IS the dangling
// trap — so the portable shape of "the closure OWNS its variable" is
// a heap int behind a shared_ptr:
std::function<int()> nextIdMaker() {
    auto i = std::make_shared<int>(0);  // shared so it outlives this scope!
    return [i] {                        // captures the shared_ptr by value;
        return ++(*i);                  // the int lives on the heap —
    };                                  // every call mutates the ONE int.
}                                       // DANGER: capturing a plain local by
                                        // reference into a returned closure
                                        // is undefined behavior in C++
                                        // (dangling). Go's GC makes this
                                        // safe; C++ makes YOU manage it.

int main() {
    // Go:   nextInt := intCounter(); fmt.Println(nextInt())
    auto nextInt = intCounter();
    std::cout << nextInt() << std::endl;  // 1
    std::cout << nextInt() << std::endl;  // 2

    // Go:   nextId := nextIdMaker(); fmt.Println(nextId())
    auto nextId = nextIdMaker();
    std::cout << nextId() << std::endl;   // 1
    std::cout << nextId() << std::endl;   // 2

    // Capture cheat sheet (the [...] in [](...) {...}):
    //   []        capture nothing          (like a Go func with no free vars)
    //   [x]       copy of x                (snapshot at lambda creation)
    //   [&x]      reference to x           (shares, but x must outlive!)
    //   [&]       reference to everything used
    //   [=]       copy of everything used
}
