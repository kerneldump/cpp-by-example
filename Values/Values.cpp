// C++ has various value types including strings, integers, floats, and
// booleans. Here are a few basic examples.
#include <iostream>
#include <string>

int main() {
    // Strings from `<string>` can be concatenated with `+` (converting at least
    // one `"..."` C literal to `std::string` enables runtime `+`).
    std::cout << std::string("go") + "lang" << std::endl;

    // Integers and floats use the same arithmetic operators as Go; stream
    // outputs chain with `<<`.
    std::cout << "1+1 = " << 1 + 1 << std::endl;
    std::cout << "7.0/3.0 = " << 7.0 / 3.0 << std::endl;

    // Boolean operators (`&&`, `||`, `!`) match Go. Note that `std::cout`
    // prints booleans as `1`/`0` by default unless `std::boolalpha` is enabled.
    std::cout << (true && false) << std::endl;
    std::cout << (true || false) << std::endl;
    std::cout << (!true) << std::endl;
}
