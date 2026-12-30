// This example introduces CONSTANTS — the gobyexample "Constants" page:
// typed constants, big untyped numeric constants, and iota-style enums.

#include <iostream>
#include <string>

// Go:   const s string = "constant"
// C++ `const` on a local ≈ Go const for practical purposes (can't
// reassign). The bigger difference: Go const must be a COMPILE-time
// constant; C++ const can be a runtime value ("const just means
// *don't touch*"). For Go-exact semantics use constexpr (below) — the
// compiler rejects anything not computable at compile time.
int main() {
    const std::string s = "constant";
    std::cout << s << std::endl;

    // Go:   const n = 5000000000            // untyped integer constant
    //       const d = 3e20 / n              // untyped FLOAT constant
    //       fmt.Println(d)                  // 6e+10
    //       fmt.Println(int64(d))           // 60000000000
    //       fmt.Println(float64(n))         // 5e+09
    //
    // Go's "untyped constants" are its secret weapon: 5e9 has no type
    // until used, so it fits int32... wait, it doesn't — that's the
    // point of Go's example (5e9 overflows int but is legal as untyped
    // until converted to int64). C++ has NO untyped constants: you pick
    // a type, and it must be wide enough. constexpr = compile-time.
    constexpr long long n = 5000000000;      // must say long long up front
    constexpr double d = 3e20 / n;           // Go's d; double is the untyped-
    std::cout << d << std::endl;             // float constant's nearest match
    std::cout << static_cast<long long>(d) << std::endl;   // int64(d)
    std::cout << static_cast<double>(n) << std::endl;      // float64(n)

    // Go:   type Weekday int
    //       const ( Sunday Weekday = iota; Monday; Tuesday; ... )
    // iota (auto-incrementing const per line) has NO stdlib equivalent.
    // C++ enums do the same numbering implicitly — the enumerator list
    // IS iota:
    enum Weekday { Sunday, Monday, Tuesday, Wednesday };  // 0,1,2,3 implicit
    std::cout << "Sunday=" << Sunday << " Wednesday=" << Wednesday << std::endl;
    // Prefer `enum class` for type safety (see the Enums topic next).
}
