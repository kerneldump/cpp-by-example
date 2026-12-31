// C++ supports anonymous functions (lambdas), which form closures by
// capturing variables from an enclosing scope. Unlike Go, where closures
// capture free variables automatically, C++ lambdas list captures explicitly
// in `[...]`.
#include <functional>
#include <iostream>
#include <memory>

// `intCounter` returns a `std::function<int()>` holding a lambda that captures
// `i` by value (`[i]`); `mutable` lets each closure update its private copy.
std::function<int()> intCounter() {
    int i = 0;
    return [i]() mutable {
        return ++i;
    };
}

// Where Go's escape analysis promotes captured locals to the heap, capturing a
// C++ stack local by reference (`[&i]`) and returning it would dangle;
// `std::shared_ptr` provides explicit heap-backed shared state.
std::function<int()> nextIdMaker() {
    auto i = std::make_shared<int>(0);
    return [i] {
        return ++(*i);
    };
}

int main() {
    // Each call to `nextInt()` increments its own captured counter.
    auto nextInt = intCounter();
    std::cout << nextInt() << std::endl;
    std::cout << nextInt() << std::endl;

    // A fresh closure backed by `std::shared_ptr` starts independently at 0.
    auto nextId = nextIdMaker();
    std::cout << nextId() << std::endl;
    std::cout << nextId() << std::endl;
}
