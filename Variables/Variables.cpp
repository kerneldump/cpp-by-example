// This example shows how to declare and initialize variables in C++,
// mirroring gobyexample.com's "Variables" page. The headline surprise
// for a Go programmer: C++ does NOT zero-initialize locals for you —
// see `e` below.

#include <iostream>
#include <string>

int main() {

    // Go:   var a = "initial"
    //
    // C++ declares by writing `type name = value`. There is no `var`
    // keyword for this (C++11's `auto` plays that role — see `f`).
    // We use std::string, not the raw "..." type, so the variable
    // behaves like Go's string: copyable, comparable, knows its length.
    std::string a = "initial";
    std::cout << a << std::endl;

    // Go:   var b, c int = 1, 2
    //
    // C++ lets one type prefix several declarations, like `var x, y int`
    // in Go — but each variable needs its own initializer (no `= 1, 2`
    // pairing trick).
    int b = 1, c = 2;
    std::cout << b << " " << c << std::endl;

    // Go:   var d = true
    // bool is a real built-in type in C++ (in Go, bool is too — but
    // C++ also lets ints act as booleans, which is a common bug source).
    bool d = true;
    std::cout << std::boolalpha;  // print true/false like Go, not 1/0
    std::cout << d << std::endl;

    // Go:   var e int
    // fmt.Println(e)  ->  0, because Go zero-values every declaration.
    //
    // THE BIG TRAP: in C++, `int e;` leaves e holding garbage (indeterminate
    // value — reading it is undefined behavior, not a compile error).
    // The Go-equivalent "give me 0" spelling is `{}` value-initialization:
    int e{};          // guaranteed 0, like Go's zero value
    std::cout << e << std::endl;

    // Go:   f := "apple"
    //
    // `auto` is C++'s ":=" — the type is inferred from the initializer.
    // The std::string{...} matters: with plain auto f = "apple", f is a
    // const char* pointer (a C string), NOT a std::string — no .size(),
    // no +, easy footgun. Braces pin the inferred type to std::string.
    auto f = std::string{"apple"};
    std::cout << f << std::endl;

    // Extra idiom to know: `const auto g = 42;` is the Go-like way to
    // declare a compile-time constant; C++ also has constexpr for
    // truly compile-time evaluation.
}
