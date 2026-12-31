// C++ supports recursive functions and self-referential closures. Unlike Go's
// dynamically growing goroutine stacks, C++ runs on fixed-size OS thread stacks
// (~8 MB by default), so unbounded recursion Depth risks stack overflow unless
// converted to a tail call or loop.
#include <functional>
#include <iostream>

// This `fact` function calls itself until reaching the base case of `fact(0)`.
int fact(int n) {
    if (n == 0) return 1;
    return n * fact(n - 1);
}

int main() {
    std::cout << fact(7) << std::endl;

    // Just like Go's `var fib func(n int) int`, a recursive lambda using
    // `std::function` declares the variable first and captures it by reference
    // (`[&fib]`), since capturing by value would copy an empty `std::function`.
    std::function<int(int)> fib;
    fib = [&fib](int n) -> int {
        if (n < 2) return n;
        return fib(n - 1) + fib(n - 2);
    };
    std::cout << fib(7) << std::endl;

    // Passing a generic lambda to itself avoids `std::function` type-erasure
    // overhead altogether and lets the compiler inline recursive calls.
    auto fact2 = [](auto&& self, int n) -> int {
        if (n == 0) return 1;
        return n * self(self, n - 1);
    };
    std::cout << fact2(fact2, 7) << std::endl;
}
