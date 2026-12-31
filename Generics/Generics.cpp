// C++ templates predate Go 1.18 generics by three decades and monomorphize
// per type in a similar way. In C++17, type constraints are expressed with
// `static_assert` and `<type_traits>` (C++20 adds `concepts` and `requires`).
#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

// `plus` accepts any arithmetic type `T`. Without `static_assert`, C++
// templates duck-type on `operator+` (including `std::string`); adding the
// assertion enforces a numeric constraint with a clear compile-time message.
template <typename T>
T plus(T a, T b) {
    static_assert(std::is_arithmetic_v<T>, "T must be a number type");
    return a + b;
}

// `mapVec` mirrors `func Map[T, U any](s []T, f func(T) U) []U`. Putting `U`
// first lets callers write `mapVec<std::string>(vec, fn)` while `T` and `F`
// are deduced from the arguments without `std::function` type-erasure overhead.
template <typename U, typename T, typename F>
std::vector<U> mapVec(const std::vector<T>& s, F f) {
    std::vector<U> out;
    out.reserve(s.size());
    for (const auto& v : s) out.push_back(f(v));
    return out;
}

int main() {
    // Template type arguments are deduced from the call arguments, or can be
    // specified explicitly as `plus<int>(1, 2)`.
    std::cout << plus(1, 2) << std::endl;
    std::cout << plus(1.5, 2.25) << std::endl;
    std::cout << plus<int>(1, 2) << std::endl;

    auto doubled = mapVec<std::string>(
        std::vector<int>{1, 2, 3},
        [](int x) { return std::to_string(x * 2); });
    for (const auto& d : doubled) std::cout << d << " ";
    std::cout << std::endl;
}
