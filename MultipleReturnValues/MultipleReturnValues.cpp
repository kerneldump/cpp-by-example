// Go has built-in multiple return values; C++17 combines `std::pair` or
// `std::tuple` with structured bindings (`auto [a, b] = ...`) for similar
// call-site ergonomics.
#include <iostream>
#include <string>
#include <tuple>
#include <utility>

std::pair<int, int> vals() { return {3, 7}; }

std::tuple<int, std::string, std::string> threeVals() {
    return {1, "foo", ""};
}

int main() {
    auto [a, b] = vals();
    std::cout << a << std::endl;
    std::cout << b << std::endl;

    // C++17 has no true blank identifier: `_` is an ordinary variable name, so
    // discarding multiple bindings in one scope requires distinct names.
    auto [_, c] = vals();
    std::cout << c << std::endl;
    auto [ignored, d] = vals();
    (void)ignored;

    // `std::tie` unpacks into already-declared variables.
    int a2, b2;
    std::tie(a2, b2) = vals();
    std::cout << a2 + b2 << std::endl;

    auto [n, s, err] = threeVals();
    std::cout << n << std::endl;
    std::cout << s << std::endl;
    if (!err.empty()) std::cout << "Error: " << err << std::endl;
    else std::cout << "(no error)" << std::endl;
}
