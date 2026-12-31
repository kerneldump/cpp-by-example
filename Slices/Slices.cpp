// `std::vector<T>` covers most uses of Go slices (`[]T`), with one semantic
// difference: a Go slice is a `{ptr, len, cap}` view over shared backing
// storage, whereas `std::vector` owns its storage and copies deeply (C++20 adds
// `std::span<T>` for non-owning slice views).
#include <iostream>
#include <string>
#include <vector>

namespace {
void print(const std::string& label, const std::vector<std::string>& v) {
    std::cout << label << ": [";
    for (size_t i = 0; i < v.size(); ++i) std::cout << (i ? " " : "") << v[i];
    std::cout << "]" << std::endl;
}
}  // namespace

int main() {
    // An empty `std::vector` has `size() == 0`; C++ does not distinguish a
    // `nil` slice from a zero-length slice.
    std::vector<std::string> s;
    std::cout << "uninit: [] false " << std::boolalpha << s.empty()
              << " (Go nil=true)" << std::endl;

    // `assign(3, "")` pre-fills three empty strings like `make([]string, 3)`.
    s.assign(3, "");
    std::cout << "emp: [";
    for (size_t i = 0; i < s.size(); ++i) std::cout << (i ? " " : "") << s[i];
    std::cout << "] len: " << s.size() << " cap: " << s.capacity() << std::endl;

    s[0] = "a"; s[1] = "b"; s[2] = "c";
    print("set", s);
    std::cout << "get: " << s[2] << std::endl;
    std::cout << "len: " << s.size() << std::endl;

    // `push_back` appends in place (`s = append(s, ...)`).
    s.push_back("d");
    s.push_back("e");
    s.push_back("f");
    print("apd", s);

    // Copy construction duplicates the vector (`copy(c, s)`).
    std::vector<std::string> c(s);
    print("cpy", c);

    // Iterator sub-ranges construct a new `std::vector` copy rather than an
    // aliasing view over `s`.
    std::vector<std::string> l(s.begin() + 2, s.begin() + 5);
    print("sl1", l);
    l = std::vector<std::string>(s.begin(), s.begin() + 5);
    print("sl2", l);
    l = std::vector<std::string>(s.begin() + 2, s.end());
    print("sl3", l);

    // `operator==` compares two vectors element-by-element (`slices.Equal`).
    std::vector<std::string> t{"g", "h", "i"};
    print("dcl", t);
    std::vector<std::string> t2{"g", "h", "i"};
    if (t == t2) std::cout << "t == t2" << std::endl;

    // Nested vectors build jagged 2D structures (`[][]int`).
    std::vector<std::vector<int>> twoD(3);
    for (int i = 0; i < 3; ++i) {
        twoD[i].resize(i + 1);
        for (int j = 0; j < i + 1; ++j) twoD[i][j] = i + j;
    }
    std::cout << "2d:  [";
    for (int i = 0; i < 3; ++i) {
        std::cout << (i ? " " : "") << "[";
        for (size_t j = 0; j < twoD[i].size(); ++j)
            std::cout << (j ? " " : "") << twoD[i][j];
        std::cout << "]";
    }
    std::cout << "]" << std::endl;
}
