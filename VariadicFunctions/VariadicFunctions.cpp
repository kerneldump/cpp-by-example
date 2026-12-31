// Go's `nums ...int` packs variable arguments into a slice and supports
// `sum(nums...)` slice spreading. C++ splits those use cases across
// `std::initializer_list`, variadic template parameter packs, and containers.
#include <iostream>
#include <numeric>
#include <tuple>
#include <vector>

// `std::initializer_list<int>` handles homogeneous variable arguments with
// brace syntax at the call site: `sumInit({1, 2, 3})`.
void sumInit(std::initializer_list<int> nums) {
    std::cout << "[";
    bool first = true;
    for (int n : nums) { std::cout << (first ? "" : " ") << n; first = false; }
    std::cout << "] ";
    int total = 0;
    for (int n : nums) total += n;
    std::cout << total << std::endl;
}

// A template parameter pack `Ints...` accepts zero or more brace-free arguments
// of deduced types at compile time.
template <class... Ints>
void sumPack(Ints... rest) {
    std::vector<int> nums{rest...};
    std::cout << "[";
    for (size_t i = 0; i < nums.size(); ++i)
        std::cout << (i ? " " : "") << nums[i];
    std::cout << "] " << std::accumulate(nums.begin(), nums.end(), 0) << std::endl;
}

// C++ has no runtime spread operator (`sum(vec...)`) for `std::vector`, so
// functions that accept an existing dynamic sequence take `const std::vector<int>&`
// (or `std::span<const int>` in C++20).
void sumVec(const std::vector<int>& nums) {
    std::cout << "[";
    for (size_t i = 0; i < nums.size(); ++i)
        std::cout << (i ? " " : "") << nums[i];
    std::cout << "] " << std::accumulate(nums.begin(), nums.end(), 0) << std::endl;
}

int main() {
    sumInit({1, 2});
    sumInit({1, 2, 3});

    std::vector<int> nums = {1, 2, 3, 4};
    sumVec(nums);

    sumPack(1, 2);
    sumPack(1, 2, 3);

    // `std::apply` spreads a compile-time `std::tuple` into a callable; C++17
    // fold expressions `(0 + ... + ns)` sum the pack without a loop.
    std::cout << std::apply([](auto... ns) {
        return (0 + ... + ns);
    }, std::make_tuple(1, 2, 3, 4)) << " (apply+fold)\n";
}
