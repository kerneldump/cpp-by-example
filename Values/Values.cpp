// This example introduces C++ values: strings, numbers and booleans,
// and the operators that work on them. The direct counterpart of
// gobyexample.com's "Values" page.

// iostream gives us std::cout (Go's fmt/os.Stdout); <string> gives us
// std::string (Go has a built-in string type, C++ ships it in a header).
#include <iostream>
#include <string>

int main() {

    // Go:   fmt.Println("go" + "lang")
    //
    // In Go, "go" + "lang" just works. In C++, two adjacent string
    // *literals* are concatenated by the compiler, but runtime `+` on
    // strings needs std::string. Using std::string on one side makes
    // the other convert automatically.
    std::cout << std::string("go") + "lang" << std::endl;

    // Go:   fmt.Println("1+1 =", 1+1)
    //
    // Integer arithmetic looks the same as Go. One difference to know:
    // C++ has no fmt.Println-style variadic printing, so we chain
    // pieces with << instead of passing several arguments.
    std::cout << "1+1 = " << 1 + 1 << std::endl;

    // Go:   fmt.Println("7.0/3.0 =", 7.0/3.0)
    //
    // Floating-point division works the same. The classic C++ trap:
    // 7/3 (both ints) would truncate to 2 — Go has the same integer
    // division rule, but Go's 7.0/3.0 vs C++'s 7.0/3.0 both stay float.
    std::cout << "7.0/3.0 = " << 7.0 / 3.0 << std::endl;

    // Go:   fmt.Println(true && false)
    // C++ booleans are literally spelled true/false, and && works the
    // same way (with the same short-circuit behavior as Go).
    std::cout << (true && false) << std::endl;  // prints 1 or 0, see note below

    // Go:   fmt.Println(true || false)
    std::cout << (true || false) << std::endl;

    // Go:   fmt.Println(!true)
    // ! negates booleans in both languages.
    std::cout << (!true) << std::endl;

    // NOTE for the Go programmer: unlike fmt.Println, std::cout prints
    // bools as 1/0, not true/false. To get Go-like output you would say
    //     std::cout << std::boolalpha;   // once, before the prints above
    // which switches the stream to spell booleans as true/false.
    // We keep 1/0 here to show C++'s default behavior.
}
