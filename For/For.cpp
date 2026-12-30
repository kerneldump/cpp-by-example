// FOR LOOPS — the gobyexample "For" page. Go has ONE loop keyword;
// C++ has THREE (for, while, do-while) plus range-for since C++11.
// This example ports each Go form and adds the two C++-only forms.

#include <iostream>
#include <string>
#include <vector>

int main() {
    // Go:   for i := 1; i <= 3; i++ { fmt.Println(i) }
    // Identical in C++ — the three-part for is the common subset (and
    // the C++ version lets i's scope die at the loop, which Go does too
    // since 1.22-ish; in C++ it always has).
    for (int i = 1; i <= 3; ++i) std::cout << i << std::endl;

    // Go:   i := 0; for i < 3 { ... }        (while-style for)
    int i = 0;
    while (i < 3) { std::cout << "while: " << i << std::endl; ++i; }
    // C++ spells this `while` and reserves `for` for counted loops —
    // a readability convention Go can't enforce with one keyword.

    // do-while: body runs AT LEAST ONCE (condition at the bottom).
    // Go has no equivalent — you'd hoist the first iteration manually.
    int input = 42;                      // pretend it came from a prompt
    do { std::cout << "do-while ran once: " << input << std::endl; } while (false);

    // Go:   for { if ... { break } }         (infinite + break)
    int n = 0;
    for (;;) {                           // for(;;) is THE C++ infinite loop
        if (n >= 3) break;               // break: identical meaning
        ++n;
    }
    std::cout << "broke out at n=" << n << std::endl;

    // Go:   for k := 1; k <= 3; k++ { if k == 2 { continue }; ... }
    for (int k = 1; k <= 3; ++k) {
        if (k == 2) continue;            // continue: identical meaning
        std::cout << "k is " << k << std::endl;
    }

    // Go:   for _, v := range coll { }   → range-for (C++11):
    std::vector<std::string> fruits{"apple", "banana", "cherry"};
    for (const auto& fruit : fruits)     // const auto& = "copy nothing,
        std::cout << fruit << std::endl; //   mutate nothing" — the safe default
    // Ranged-for over a vector is EXACTLY Go's for range slice — with
    // one BIG divergence: Go's `for range` evaluates the slice header
    // ONCE, and appending inside the loop is completely DEFINED (you
    // simply never visit the appended items — it is not UB, a common
    // Go folklore myth). C++ is the harsh one: growth invalidates
    // iterators, so push_back during range-for is UB — crash, silent
    // garbage, or luck. Safe shapes: index with size() re-read each
    // lap, or build a second vector and swap it in.

    // Go's LABELED continue (continue Outer) exists in C++ only via
    // goto — which exists but is idiomatic only in parsers and error
    // cleanup (the famous Linux-kernel style). Real C++ refactors the
    // inner loop into a function instead; Go's labels are the outlier.
    for (int a = 0; a < 2; ++a)
        for (int b = 0; b < 2; ++b)
            if (a * b == 1) { std::cout << "found 1*1, would `break outer` in Go"
                                        << std::endl; }
}
