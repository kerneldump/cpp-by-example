// FUNCTIONS — the gobyexample "Functions" page: basic, multiple args,
// variadic, callbacks, closures, recursion.

#include <functional>   // std::function — the "func(...)...)" type
#include <iostream>
#include <memory>       // std::make_shared — keeping closure vars alive
#include <utility>      // std::pair
#include <vector>

// Go:   func plus(a int, b int) int { return a + b }
// C++'s type order is the meme: TYPE FIRST (declaration reads like the
// expression it evaluates to). Go inverted this for readability; C++
// kept C's rule and everyone stopped noticing around 1990.
int plus(int a, int b) { return a + b; }

// Go:   func plusPlus(a, b, c int) int
int plusPlus(int a, int b, int c) { return a + b + c; }

// Go:   func ints(nums ...int) { for _, num := range nums {...} }
// Variadic: no "..." keyword — pass a std::vector (or std::span in
// C++20, which is the zero-copy slice equivalent).
int sum(const std::vector<int>& nums) {
    int total = 0;
    for (int num : nums) total += num;   // range-for ≈ Go's range
    return total;
}

// Go:   func compute(n int, op func(int) int) int { return op(n) }
// First-class functions: std::function is Go's func(...) type. Any
// callable — plain function, lambda, bound method — fits it.
int compute(int n, std::function<int(int)> op) { return op(n); }

// Go:   func fib(n int) int { if n <= 1 { return n }; return fib(n-1)+fib(n-2) }
int fib(int n) {
    if (n <= 1) return n;
    return fib(n - 1) + fib(n - 2);      // recursion: identical syntax
}

int main() {
    std::cout << plus(1, 2) << std::endl;
    std::cout << plusPlus(1, 2, 3) << std::endl;

    // Go:   ints(1, 2, 3, 4, 5)  — brace-init substitutes for `...`:
    std::cout << sum({1, 2, 3, 4, 5}) << std::endl;

    // Go:   apply := func(a, b int) int { return a + b }; useIt(3, apply)
    std::function<int(int)> doubleIt = [](int x) { return x * 2; };
    std::cout << compute(21, doubleIt) << std::endl;
    // Lambdas convert to std::function implicitly — passing the raw
    // lambda (no explicit std::function variable) is the usual style.
    std::cout << compute(5, [](int x) { return x * x; }) << std::endl;

    // Go:   fmt.Println(fib(10))   // 55
    //       fmt.Println(fib(15))   // 610
    std::cout << fib(10) << std::endl;             // 55 — the page's
    std::cout << fib(15) << std::endl;             // 610  own test values

    // Go:   func nextInt() func() int { i := 0; return func() int { i++; return i } }
    // THE trap: Go captures i by reference AND ESCAPES IT TO THE HEAP
    // (escape analysis) — i outlives nextInt() automatically. The naive
    // C++ port [&i] COMPILES but dangles: i is dead when the lambda
    // runs, and you get garbage (or a crash) instead of 1 2 3.
    // The fix: shared_ptr — reference-counted, heap-backed capture, the
    // closest C++ gets to Go's "the closure owns its variables".
    auto makeCounter = [] {
        auto i = std::make_shared<int>(0);
        return [i] { return ++*i; };     // capture the SHARED_PTR by value
    };
    auto counter = makeCounter();
    std::cout << counter() << counter() << counter() << std::endl;  // 123

    // THE TWO GO FEATURES C++ LACKS:
    // 1. MULTIPLE RETURNS (a, b := f()): the idiom is std::pair/tuple —
    //    auto [q, r] = divmod(17, 5); structured bindings (C++17) make
    //    it read almost like Go. (See MultipleReturnValues topic.)
    // 2. NAMED RETURNS (func f() (result int)): no equivalent — and
    //    most C++ programmers are glad; naked returns are a Go
    //    controversy, not a envy item.
    auto divmod = [](int a, int b) { return std::pair{a / b, a % b}; };
    auto [q, r] = divmod(17, 5);         // destructuring ≈ a, b :=
    std::cout << "17/5 = " << q << " r " << r << std::endl;
}
