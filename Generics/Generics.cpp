// GENERICS — the gobyexample "Generics" page (SumIntsOrFloats[T
// ~int|int64|float64], Map[T, U], type inference).

// C++ invented templates in 1990; Go arrived at "generics" in 1.18
// with a deliberately small feature set. The mapping:
//   Go  func Sum[T int|float64](x, y T) T     (type parameter list)
//   C++ template <typename T> T sum(T x, T y) (template parameter list)
// Same capability; different ergonomics — Go checks at instantiation
// like C++ did pre-concepts, and Go's CONSTRAINTS (int|float64) are
// exactly C++20 concepts (C++17's answer is static_assert, below).
#include <iostream>
#include <string>
#include <type_traits>   // std::is_arithmetic_v — the constraint primitive
#include <vector>

// Go:   func SumIntsOrFloats[T int | int64 | float64](m map[string]T) T
// Our simplest version: sum two numbers of any arithmetic type.
template <typename T>
T plus(T a, T b) {
    // In C++17, constraints are runtime-checked-at-compile-time asserts
    // INSIDE the body (fires only when instantiated — Go's type-check
    // timing too). C++20 would instead write this at declaration:
    //   template <std::integral T> ... or plus(T a, T b) requires ...
    static_assert(std::is_arithmetic_v<T>, "T must be a number type");
    return a + b;
}

// Go:   func Map[T, U any](s []T, f func(T) U) []U
// C++ twist: you can only make type args EXPLICIT from the LEFT —
// mapVec<U, T> lets the caller name U (the interesting one) while T
// still infers from the slice. Go's [T, U] with partial [_, U] isn't
// a thing in either language, but C++ makes you FEEL the order more.
template <typename U, typename T, typename F>
std::vector<U> mapVec(const std::vector<T>& s, F f) {
    // F is a template parameter, NOT std::function<U(T)>: a lambda
    // doesn't implicitly convert to std::function during DEDUCTION (a
    // classic trap — you'd get this error and stare at it for an hour).
    // Bonus over std::function: no type erasure, the call specializes
    // per functor type (same reason Go's Map with func(T) U is fine —
    // Go's generics monomorphize too).
    std::vector<U> out;
    out.reserve(s.size());
    for (const auto& v : s) out.push_back(f(v));
    return out;                          // return by value = Go's new slice
}

int main() {
    // Type INFERENCE: call it like any function — T deduced from args.
    // (Go needs no [int] either when args reveal it; explicit Sum[int]
    //  ≈ plus<int>(...) here.)
    std::cout << plus(1, 2) << std::endl;             // T = int
    std::cout << plus(1.5, 2.25) << std::endl;        // T = double
    std::cout << plus<int>(1, 2) << std::endl;        // explicit type arg, like Go's Sum[int](...)
    // (plus<std::string> would COMPILE-FAIL at instantiation: the
    // static_assert below is our stand-in for a Go constraint — and
    // that's the lesson: constraints reject the wrong types with YOUR
    // message, instead of a 40-line operator+ not-found error.)

    auto doubled = mapVec<std::string>(std::vector<int>{1, 2, 3},
                                       [](int x) { return std::to_string(x * 2); });
    for (const auto& d : doubled) std::cout << d << " ";
    std::cout << std::endl;

    // WHERE GO IS BETTER (be honest with yourself):
    // - error messages: Go's are readable; C++ template diagnostics
    //   are legendary (C++20 concepts fixed much of that — another
    //   reason the c++20 upgrade pays off);
    // - monomorphization cost is the SAME in both (Go generates per
    //   instantiated type too — "generics" with copy-paste consequences);
    // - C++ can specialize per type (template<> int plus<int>(...)) —
    //   no Go equivalent; that's how stdlib handles bool/pointer oddly.
    //
    // And the pre-generics C++ trick you'll still see: templates that
    // DUCK-TYPE — a plus() WITHOUT the static_assert works on ANY type
    // with operator+ (std::string included), which is how Go's
    // interfaces-as-implicit-typing works for METHODS but not for
    // operators. Ours KEEPS the static_assert, so plus<std::string> is
    // rejected with OUR message — the deliberate opposite trade.
}
