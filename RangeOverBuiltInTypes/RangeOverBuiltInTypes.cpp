// C++11 range-`for` loops and C++17 structured bindings cover most uses of Go's
// `for ... range`, with one key string caveat: ranging over a `std::string`
// yields raw bytes rather than decoded UTF-8 code points.
#include <iostream>
#include <map>
#include <string>
#include <vector>

int main() {
    // Range-`for` iterates elements directly (`for _, num := range nums`).
    std::vector<int> nums{2, 3, 4};
    int sum = 0;
    for (int num : nums) sum += num;
    std::cout << "sum: " << sum << std::endl;

    // C++17 range-`for` has no built-in index variable, so indexed loops use a
    // classic counter (C++23 adds `std::views::enumerate`).
    for (std::size_t i = 0; i < nums.size(); ++i)
        if (nums[i] == 3) std::cout << "index: " << i << std::endl;

    // Structured bindings unpack `std::map` entries into `[k, v]` references.
    std::map<std::string, std::string> kvs{{"a", "apple"}, {"b", "banana"}};
    for (const auto& [k, v] : kvs)
        std::cout << k << " -> " << v << std::endl;

    for (const auto& [k, v] : kvs) {
        (void)v;
        std::cout << "key: " << k << std::endl;
    }

    // Indexing or ranging over `std::string` visits individual `char` bytes;
    // multi-byte UTF-8 characters require explicit decoding (see `StringsAndRunes`).
    std::string s = "go";
    for (std::size_t i = 0; i < s.size(); ++i)
        std::cout << i << " " << static_cast<int>(s[i]) << std::endl;

    std::string emoji = "héllo";
    std::cout << "bytes: " << emoji.size() << ", runes would be: 5" << std::endl;

    int arr[3] = {1, 2, 3};
    for (int v : arr) std::cout << v << " ";
    std::cout << "(array)\n";
}
