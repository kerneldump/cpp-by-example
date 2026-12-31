// In C++, variables are explicitly typed and are not zero-initialized by
// default for primitive local types — reading an uninitialized `int` is
// undefined behavior rather than `0`.
#include <iostream>
#include <string>

int main() {
    // `std::string` behaves like Go's `string` value type (`var a = "initial"`).
    std::string a = "initial";
    std::cout << a << std::endl;

    // One type can declare multiple variables, each with its own initializer.
    int b = 1, c = 2;
    std::cout << b << " " << c << std::endl;

    // `std::boolalpha` formats booleans as `true`/`false` rather than `1`/`0`.
    bool d = true;
    std::cout << std::boolalpha << d << std::endl;

    // Brace value-initialization (`int e{};`) explicitly zero-initializes a
    // local primitive, matching Go's `var e int`.
    int e{};
    std::cout << e << std::endl;

    // `auto` infers the type from the initializer like Go's `:=`. Wrapping the
    // literal in `std::string{...}` deduces `std::string` instead of `const char*`.
    auto f = std::string{"apple"};
    std::cout << f << std::endl;
}
