// Branching with `if` and `else` in C++ closely matches Go, except C++ requires
// parentheses around conditions and makes braces optional for single statements.
#include <iostream>

int main() {
    if (7 % 2 == 0) std::cout << "7 is even" << std::endl;
    else            std::cout << "7 is odd" << std::endl;

    // You can have an `if` statement without an `else`.
    if (8 % 4 == 0) std::cout << "8 is divisible by 4" << std::endl;

    // Logical operators like `&&` and `||` short-circuit identically to Go.
    if (8 % 2 == 0 || 7 % 2 == 0)
        std::cout << "either 8 or 7 are even" << std::endl;

    // C++17 added `if (init; cond)` initializers, matching Go's
    // `if num := 9; num < 0` block-scoped declaration.
    if (int num = 9; num < 0) {
        std::cout << num << " is negative" << std::endl;
    } else if (num < 10) {
        std::cout << num << " has 1 digit" << std::endl;
    } else {
        std::cout << num << " has multiple digits" << std::endl;
    }

    // Unlike Go, C++ also includes the ternary conditional expression `?:`.
    int x = 12;
    std::cout << (x > 10 ? "x is greater than 10" : "x is NOT greater than 10")
              << std::endl;
}
