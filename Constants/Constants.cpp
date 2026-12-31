// C++ distinguishes runtime read-only values (`const`) from compile-time
// constants (`constexpr`, the closer analogue to Go's `const`).
#include <iostream>
#include <string>

int main() {
    const std::string s = "constant";
    std::cout << s << std::endl;

    // Unlike Go's arbitrary-precision untyped numeric constants, C++ `constexpr`
    // values always have an explicit type chosen wide enough to hold the value.
    constexpr long long n = 5000000000;
    constexpr double d = 3e20 / n;
    std::cout << d << std::endl;
    std::cout << static_cast<long long>(d) << std::endl;
    std::cout << static_cast<double>(n) << std::endl;

    // Sequential enumerators number from `0` automatically like Go's `iota`
    // (prefer `enum class` for strong type safety; see `Enums`).
    enum Weekday { Sunday, Monday, Tuesday, Wednesday };
    std::cout << "Sunday=" << Sunday << " Wednesday=" << Wednesday << std::endl;
}
