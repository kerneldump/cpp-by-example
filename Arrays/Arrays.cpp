// Like Go's `[N]T` arrays and `[]T` slices, C++ separates fixed-size inline
// arrays (`std::array<T, N>`) from dynamically resizable heap sequences
// (`std::vector<T>`).
#include <array>
#include <iostream>
#include <string>
#include <vector>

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
    // `std::array<int, 5>` encodes the length in its type like Go's `[5]int`;
    // `{}` zero-initializes every element.
    std::array<int, 5> a{};
    for (std::size_t i = 0; i < a.size(); ++i) a[i] = static_cast<int>(i);
    print("array :", a);

    // Fixed arrays have no spare capacity, so size and capacity are equal.
    std::cout << "len : " << a.size() << std::endl;
    std::cout << "cap : " << a.size() << std::endl;

    // Nest `std::array` to build multi-dimensional arrays without C-array
    // pointer decay.
    std::array<std::array<int, 3>, 2> twoD{};
    for (std::size_t i = 0; i < twoD.size(); ++i)
        for (std::size_t j = 0; j < twoD[i].size(); ++j)
            twoD[i][j] = static_cast<int>(i + j);
    std::cout << "2d array :" << std::endl;
    for (const auto& row : twoD) print(" ", row);

    // `std::vector` grows dynamically with `push_back` (Go's `append`), though
    // copying a `std::vector` deep-copies its elements rather than aliasing a
    // shared backing array.
    std::vector<int> s{1, 2, 3};
    s.push_back(4);
    s.push_back(5);
    print("slice :", s);
    std::cout << "len : " << s.size() << std::endl;
    std::cout << "cap : " << s.capacity() << std::endl;
}
