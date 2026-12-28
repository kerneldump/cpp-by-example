// RECURSION — the gobyexample "Recursion" page: fact(7) direct
// recursion, and fib via `var fib func(n int) int` assigned a
// self-referencing closure.

// The first half is trivially identical. The second half is the page's
// real content — and C++ has the EXACT same two-step gotcha: a lambda
// that calls itself needs the variable declared first (Go: var fib
// func...; then fib = ...). C++'s spelling: std::function declared,
// then assigned, captured BY REFERENCE. Miss the reference and it
// doesn't compile — Go's version compiles wrong-looking but is fine.
#include <functional>
#include <iostream>

// Go:   func fact(n int) int { if n == 0 { return 1 }; return n * fact(n-1) }
int fact(int n) {                                  // identical shape; plain
    if (n == 0) return 1;                          // function recursion is
    return n * fact(n - 1);                        // free in both languages
}

int main() {
    std::cout << fact(7) << std::endl;             // 5040

    // Go:   var fib func(n int) int
    //       fib = func(n int) int { if n < 2 { return n }
    //                              return fib(n-1) + fib(n-2) }
    // C++:  std::function<int(int)> IS Go's `func(n int) int` type
    //       (a type-erased callable — Go's func values are exactly this,
    //       which is why the port maps 1:1):
    std::function<int(int)> fib;                   // var fib func(n int) int
    fib = [&fib](int n) -> int {                   // fib = func... ; [&fib]!
        if (n < 2) return n;                       // capture fib by REF —
        return fib(n - 1) + fib(n - 2);            // by VALUE would copy an
    };                                             // empty std::function
    std::cout << fib(7) << std::endl;              // 13

    // The trap in both: the closure references a variable, not a value.
    // Go resolved it at compile time (closure over the VAR); in C++ the
    // [&fib] capture is a reference to the std::function — and note the
    // double indirection this costs: each fib call goes through
    // std::function's type erasure (heap + virtual call), while fact()
    // above inlines. Go's func value is ALSO a heap closure + call
    // frame — the performance lesson is the same in both languages:
    // recursion through an opaque func/std::function is a pointer-chase;
    // direct recursion is cheap.

    // The C++-only alternative (no type erasure, full inlining): the
    // Y-combinator pattern — pass self as a parameter, template it:
    auto fact2 = [](auto&& self, int n) -> int {   // generic lambda: auto&&
        if (n == 0) return 1;                      // self is the lambda's
        return n * self(self, n - 1);              //   OWN type — no erasure
    };
    std::cout << fact2(fact2, 7) << std::endl;     // 5040, fully inlinable
    // (Go has nothing like this — Go's func values are always boxed.
    //  C++ templates let you do polymorphic recursion without a box;
    //  the price is the self(self) boilerplate Go simply doesn't have.)

    // Stack depth: Go grows goroutine stacks (KB → GB, no crash);
    // C++ runs on a fixed thread stack (8 MB default) — deep recursion
    // that Go absorbs is STACK OVERFLOW (SIGSEGV) in C++. The fix is
    // also C++-only: make the recursion tail-call (the fact2 above is
    // nearly tail-recursive; at -O2 compilers convert it — no stack
    // growth at all), or loop. fib(7) is safe; fib(1000000) is not.
}
