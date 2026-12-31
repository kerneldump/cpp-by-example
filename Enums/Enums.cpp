// Go builds enums out of `iota` constants and a `String()` method. C++11's
// `enum class` provides strongly typed, scoped enumerators that never convert
// implicitly to `int`.
#include <iostream>
#include <string>

enum class Season { Spring, Summer, Fall, Winter };

// Under `-Wall -Wextra -Werror`, GCC and Clang warn if a `switch` over an
// `enum class` omits an enumerator, giving compile-time exhaustiveness checking.
std::string toString(Season s) {
    switch (s) {
        case Season::Spring: return "Spring";
        case Season::Summer: return "Summer";
        case Season::Fall:   return "Fall";
        case Season::Winter: return "Winter";
    }
    return "Unknown";
}

int main() {
    for (Season s : {Season::Spring, Season::Summer, Season::Fall, Season::Winter})
        std::cout << static_cast<int>(s) << " " << toString(s) << std::endl;
}
