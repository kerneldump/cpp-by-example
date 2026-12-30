// This example introduces fixed-size arrays and their dynamic cousin,
// std::vector — the gobyexample "Arrays" page ported to C++.
//
// Go has two related types: arrays ([N]T, rare) and slices ([]T, common).
// C++ has the same split: std::array (fixed size, lives on the stack)
// and std::vector (growable, what you'll use 95% of the time — Go's slice).

#include <array>
#include <iostream>
#include <string>
#include <vector>

// Small helper to print any container Go-style: "[1 2 3]"
template <typename C>
void print(const std::string& label, const C& xs) {
    std::cout << label << " [";
    bool first = true;
    for (const auto& x : xs) {
        if (!first) std::cout << " ";
        first = false;
        std::cout << x;
    }
    std::cout << "]" << std::endl;
}

int main() {
    // Go:   var a [5]int
    //
    // std::array<T, N>: size is part of the type (like Go's [5]int).
    // `{}` zero-initializes — remember from Variables: C++ won't zero
    // a local for you unless you ask.
    std::array<int, 5> a{};
    for (std::size_t i = 0; i < a.size(); ++i) a[i] = static_cast<int>(i);
    print("array :", a);

    // Go:   len(a) / cap(a)
    // std::array knows its size; cap is always size (no spare capacity
    // concept — unlike Go slices, an array never has hidden extra room).
    std::cout << "len : " << a.size() << std::endl;
    std::cout << "cap : " << a.size() << std::endl;

    // Go:   var twoD [2][3]int
    // Nest std::array the same way. Beware: "array of array" in C is
    // pointer decay soup; std::array avoids all of it, at the cost of
    // verbose types — reach for `auto` (Go's :=) when declaring these.
    std::array<std::array<int, 3>, 2> twoD{};
    for (std::size_t i = 0; i < twoD.size(); ++i)
        for (std::size_t j = 0; j < twoD[i].size(); ++j)
            twoD[i][j] = static_cast<int>(i + j);
    std::cout << "2d array :" << std::endl;
    for (const auto& row : twoD) print(" ", row);

    // Go:   s := make([]string, 3)  /  s = append(s, "x")
    //
    // std::vector is Go's slice: heap-allocated, grows with push_back
    // (Go's append). Like slices, vectors can outgrow capacity and
    // relocate — but unlike Go, copying a vector COPIES the data
    // (no shared-backing-array surprises).
    std::vector<int> s{1, 2, 3};        // brace-init list, like a literal
    s.push_back(4);                      // s = append(s, 4)
    s.push_back(5);
    print("slice :", s);
    std::cout << "len : " << s.size() << std::endl;
    std::cout << "cap : " << s.capacity() << std::endl;  // real spare capacity!
}
