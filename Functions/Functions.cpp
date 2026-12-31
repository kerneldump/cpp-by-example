// Functions in C++ place the return type before the function name and specify
// each parameter's type explicitly.
#include <functional>
#include <iostream>
#include <memory>
#include <utility>
#include <vector>

int plus(int a, int b) { return a + b; }

int plusPlus(int a, int b, int c) { return a + b + c; }

int sum(const std::vector<int>& nums) {
    int total = 0;
    for (int num : nums) total += num;
    return total;
}

// `std::function<int(int)>` holds any callable matching `func(int) int`.
int compute(int n, std::function<int(int)> op) { return op(n); }

int fib(int n) {
    if (n <= 1) return n;
    return fib(n - 1) + fib(n - 2);
}

int main() {
    std::cout << plus(1, 2) << std::endl;
    std::cout << plusPlus(1, 2, 3) << std::endl;
    std::cout << sum({1, 2, 3, 4, 5}) << std::endl;

    std::function<int(int)> doubleIt = [](int x) { return x * 2; };
    std::cout << compute(21, doubleIt) << std::endl;
    std::cout << compute(5, [](int x) { return x * x; }) << std::endl;

    std::cout << fib(10) << std::endl;
    std::cout << fib(15) << std::endl;

    // A returned closure that owns mutable state uses `std::make_shared` (or a
    // `mutable` by-value capture) so no stack reference dangles after return.
    auto makeCounter = [] {
        auto i = std::make_shared<int>(0);
        return [i] { return ++*i; };
    };
    auto counter = makeCounter();
    std::cout << counter() << counter() << counter() << std::endl;

    // `std::pair`/`std::tuple` with C++17 structured bindings model multiple
    // return values (`see MultipleReturnValues`).
    auto divmod = [](int a, int b) { return std::pair{a / b, a % b}; };
    auto [q, r] = divmod(17, 5);
    std::cout << "17/5 = " << q << " r " << r << std::endl;
}
