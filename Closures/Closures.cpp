// C++ supports anonymous functions (lambdas), which can form closures by
// capturing variables from an enclosing scope. Unlike Go, where closures
// capture free variables automatically, C++ lambdas declare their captures
// explicitly in `[...]`.
#include <functional>
#include <iostream>
#include <memory>

// `intCounter` returns a `std::function<int()>` holding a lambda that
// captures `i` by value (`[i]`). Marking the lambda `mutable` lets each
// closure mutate its own private copy of `i`.
std::function<int()> intCounter() {
    int i = 0;
    return [i]() mutable {
        return ++i;
    };
}

// In Go, `func() int { i := 0; return func() int { i++; return i } }`
// captures the variable `i` and escape analysis moves `i` to the heap so
// it outlives the outer function. In C++, capturing a stack local by
// reference (`[&i]`) and returning the lambda would leave a dangling
// reference; wrapping the state in `std::shared_ptr` gives heap-backed
// shared ownership.
std::function<int()> nextIdMaker() {
    auto i = std::make_shared<int>(0);
    return [i] {
        return ++(*i);
    };
}

int main() {
    // Calling `intCounter` creates a fresh counter starting at 0; each call
    // to `nextInt()` increments its captured state.
    auto nextInt = intCounter();
    std::cout << nextInt() << std::endl;
    std::cout << nextInt() << std::endl;

    // A second closure backed by `std::shared_ptr` behaves the same way,
    // and copies of `nextId` would share the same underlying `int`.
    auto nextId = nextIdMaker();
    std::cout << nextId() << std::endl;
    std::cout << nextId() << std::endl;

    // Common C++ lambda capture forms:
    //   []     capture nothing
    //   [x]    capture a copy of x
    //   [&x]   capture x by reference (x must outlive the closure)
    //   [=]    copy all referenced locals
    //   [&]    reference all referenced locals
}
