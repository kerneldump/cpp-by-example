// MULTIPLE RETURN VALUES — the gobyexample "Multiple Return Values"
// page (vals() (int, int), multi-assign, blank identifier).

// Go's multiple returns are so core to the language that `v, ok :=`
// and `x, err :=` ARE Go. C++17's answer is std::tuple + structured
// bindings, and it's genuinely close — the friction is in the CALL
// SITE ergonomics (declaring the tuple type) and the discard idiom.
#include <iostream>
#include <string>
#include <tuple>    // std::tuple, std::tie
#include <utility>  // std::pair

// Go:   func vals() (int, int) { return 3, 7 }
// C++ pair for TWO (deduced, cheap), tuple for three+.
std::pair<int, int> vals() { return {3, 7}; }   // return {3,7} ≈ return 3, 7

// Go:   func three() (int, string, error) — the real-world shape
std::tuple<int, std::string, std::string> threeVals() {
    return {1, "foo", ""};                       // "" == nil error (hack:
}                                                //   see CustomErrors for
                                                 //   the honest error type

int main() {
    // Go:   a, b := vals()
    auto [a, b] = vals();          // STRUCTURED BINDINGS (C++17) — the
    std::cout << a << std::endl;   // closest C++ gets to `:=`: names come
    std::cout << b << std::endl;   // out of the tuple, types are deduced.

    // Go:   _, c := vals()         — blank identifier discards.
    // C++ has the EXACT equivalent: the unnamed binding.
    auto [_, c] = vals();          // C++17 lets you write `_` — BUT:
    std::cout << c << std::endl;   // [17/17] caution: _ is a REAL name in
                                   // C++ (two `auto [_, x]` in one scope
                                   // collide); multiple discards need a
                                   // real name you ignore, or (void)casts.
    auto [ignored, d] = vals();    // the C++ convention for a 2nd discard:
    (void)ignored;                 // named + void-cast to silence -Wunused

    // Pre-C++17 you'd see this (still in legacy code):
    int a2, b2;
    std::tie(a2, b2) = vals();     // tie = "assign into existing vars"
    std::cout << a2 + b2 << std::endl;

    // Three values, tuple + bindings:
    auto [n, s, err] = threeVals();
    std::cout << n << std::endl;
    std::cout << s << std::endl;
    if (!err.empty()) std::cout << "Error: " << err << std::endl;
    else std::cout << "(no error)" << std::endl;

    // The deeper Go feature hidden in multi-return: `v, ok := m[k]` and
    // `x, err := f()` — the "value + status" TUPLE IDIOM. C++ splits it:
    //   - std::optional<T> for (T, bool)   — exists (ClosingChannels)
    //   - exceptions for (T, error)        — the default
    //   - std::expected<T, E> for both     — C++23, the Go-shaped one
    // Go made the tuple famous; C++ is catching up one standard at a time.
}
