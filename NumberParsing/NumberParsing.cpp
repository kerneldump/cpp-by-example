// C++ provides two standard ways to parse numbers from strings: `<string>`
// helpers (`std::stoi`, `std::stod`) that throw exceptions on invalid input,
// and C++17 `std::from_chars` (`<charconv>`), which returns an error code
// without allocations or locale overhead.
#include <charconv>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

int main() {
    // `std::stod` and `std::stoll` mirror `strconv.ParseFloat` and `ParseInt`.
    // Passing base `0` auto-detects `0x` hex prefixes just like `ParseInt(..., 0, 64)`.
    double f = std::stod("1.234");
    std::cout << f << std::endl;

    long long i = std::stoll("123", nullptr, 10);
    std::cout << i << std::endl;

    long long d = std::stoll("0x1c8", nullptr, 0);
    std::cout << d << std::endl;

    unsigned long long u = std::stoull("789", nullptr, 10);
    std::cout << u << std::endl;

    // `std::stoi` is the convenient base-10 integer parser (`strconv.Atoi`),
    // throwing `std::invalid_argument` or `std::out_of_range` on bad input.
    int k = std::stoi("135");
    std::cout << k << std::endl;

    try {
        int bad = std::stoi("wat");
        (void)bad;
    } catch (const std::invalid_argument&) {
        std::cout << "parsing \"wat\": invalid syntax" << std::endl;
    }

    // `std::from_chars` parses `[first, last)` and returns `{ptr, ec}` — closer
    // to Go's `(value, err)` style. Check `ptr == input.data() + input.size()`
    // when trailing non-digits should be rejected.
    int num = 0;
    std::string_view input = "42x";
    auto [ptr, ec] = std::from_chars(input.data(), input.data() + input.size(), num);
    if (ec == std::errc()) {
        std::cout << "from_chars: " << num << std::endl;
        std::cout << "stopped at offset " << (ptr - input.data()) << std::endl;
    }
}
