// C++ `switch` requires explicit `break` statements to prevent fallthrough
// (`[[fallthrough]];` marks intentional fallthrough in C++17), and `std::variant`
// with `std::visit` provides a closed-set counterpart to Go's type `switch`.
#include <ctime>
#include <iostream>
#include <string>
#include <type_traits>
#include <variant>

// Helper combining multiple lambdas into one visitor for `std::visit`.
template <class... Ts>
struct Overloaded : Ts... { using Ts::operator()...; };
template <class... Ts> Overloaded(Ts...) -> Overloaded<Ts...>;

template <class T> const char* typeName() {
    if constexpr (std::is_same_v<T, bool>) return "bool";
    else if constexpr (std::is_same_v<T, int>) return "int";
    else return "string";
}

int main() {
    int i = 2;
    std::cout << "Write " << i << " as ";
    switch (i) {
        case 1: std::cout << "one\n"; break;
        case 2: std::cout << "two\n"; break;
        case 3: std::cout << "three\n"; break;
    }

    // Stack multiple `case` labels to share one branch (`case Saturday, Sunday:`).
    std::time_t now = std::time(nullptr);
    std::tm tm{};
    localtime_r(&now, &tm);
    switch (tm.tm_wday) {
        case 0:
        case 6: std::cout << "It's the weekend" << std::endl; break;
        default: std::cout << "It's a weekday" << std::endl;
    }

    // C++ `case` labels must be compile-time constants, so Go's tagless
    // `switch { case cond: ... }` maps to an `if` / `else` chain.
    if (tm.tm_hour < 12) std::cout << "It's before noon" << std::endl;
    else                 std::cout << "It's after noon" << std::endl;

    // `std::visit` dispatches over `std::variant` alternatives with compile-time
    // exhaustiveness checking, analogous to `switch t := i.(type)` over a fixed
    // set of types.
    auto whatAmI = [](std::variant<bool, int, std::string> v) {
        std::visit(Overloaded{
            [](bool) { std::cout << "I'm a bool" << std::endl; },
            [](int)  { std::cout << "I'm an int" << std::endl; },
            [](const std::string&) {
                std::cout << "Don't know type " << typeName<std::string>()
                          << std::endl;
            }},
            v);
    };
    whatAmI(true);
    whatAmI(1);
    whatAmI(std::string("hey"));
}
