// Go uses `for` as its single looping construct; C++ provides `for`, `while`,
// `do-while`, and C++11 range-`for`.
#include <iostream>
#include <string>
#include <vector>

int main() {
    // Classic three-part `for` loop (`for i := 1; i <= 3; i++`).
    for (int i = 1; i <= 3; ++i) std::cout << i << std::endl;

    // Condition-only loops are written with `while` in C++.
    int i = 0;
    while (i < 3) { std::cout << "while: " << i << std::endl; ++i; }

    // `do-while` runs its body at least once before testing the condition.
    int input = 42;
    do {
        std::cout << "do-while ran once: " << input << std::endl;
    } while (false);

    // `for (;;)` loops until `break` or `return`, matching Go's bare `for {}`.
    int n = 0;
    for (;;) {
        if (n >= 3) break;
        ++n;
    }
    std::cout << "broke out at n=" << n << std::endl;

    for (int k = 1; k <= 3; ++k) {
        if (k == 2) continue;
        std::cout << "k is " << k << std::endl;
    }

    // Range-`for` (`const auto&`) iterates elements without copying. Note that
    // growing a `std::vector` mid-loop invalidates iterators (undefined behavior,
    // unlike Go where `append` during `for range` is well-defined).
    std::vector<std::string> fruits{"apple", "banana", "cherry"};
    for (const auto& fruit : fruits)
        std::cout << fruit << std::endl;

    // C++ has no labeled `break`/`continue`; nested loop exits refactor into a
    // helper function (or `goto` in low-level code).
    for (int a = 0; a < 2; ++a)
        for (int b = 0; b < 2; ++b)
            if (a * b == 1)
                std::cout << "found 1*1, would `break outer` in Go" << std::endl;
}
