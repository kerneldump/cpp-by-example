// IF/ELSE — the gobyexample "If/Else" page. The most direct port in
// the whole project: the syntax overlap is nearly total.

#include <iostream>

int main() {
    // Go:   if 7%2 == 0 { fmt.Println("7 is even") } else { fmt.Println("7 is odd") }
    // Identical except Go drops the parentheses AROUND the condition and
    // requires the braces; C++ allows omitting braces (the source of
    // Apple's famous "goto fail" bug — Go's mandatory braces are the
    // lesson learned 30 years later; C++17 added `if constexpr`, the
    // compile-time branch template writers lean on — Go needs none of
    // it, generics that differ per type are just… different code).
    if (7 % 2 == 0) std::cout << "7 is even" << std::endl;
    else            std::cout << "7 is odd" << std::endl;

    // if without else: fine in both languages.
    if (8 % 4 == 0) std::cout << "8 is divisible by 4" << std::endl;

    // Logical operators: && || ! — same symbols, same short-circuit.
    if (8 % 2 == 0 || 7 % 2 == 0) std::cout << "either 8 or 7 are even" << std::endl;

    // GO'S SIGNATURE if-TRICK: "a statement can precede conditionals"
    //   if num := 9; num < 0 { ... } else if num < 10 { ... }
    // C++17 added EXACTLY this: the if-with-initializer. The variable
    // scopes to the if/else chain only — Go programmers will feel at home:
    if (int num = 9; num < 0) {
        std::cout << num << " is negative" << std::endl;
    } else if (num < 10) {
        std::cout << num << " has 1 digit" << std::endl;
    } else {
        std::cout << num << " has multiple digits" << std::endl;
    }
    // `num` is out of scope past the `if`/`else` chain, matching Go.

    // C++ provides the ternary `?:` expression (which Go intentionally omitted).
    // Note that the false arm covers `x <= 10`, including `x == 10` — Go's
    // explicit `if / else if / else` makes three-way cases harder to mislabel.
    int x = 12;
    std::cout << (x > 10 ? "x is greater than 10" : "x is NOT greater than 10")
              << std::endl;

    // There are no parentheses REQUIRED around conditions in... neither?
    // (C++ requires them — the one syntax rule that made Go's version
    // look cleaner. Braces: mandatory in both for the style guides.)
}
