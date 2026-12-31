// C++ `<algorithm>` provides `std::sort` (in-place introsort, `O(n log n)`
// worst-case, unstable — matching the complexity and stability properties of
// Go's `slices.Sort`).
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

namespace {
template <typename T>
void print(const std::string& label, const std::vector<T>& v) {
    std::cout << label << " [";
    for (size_t i = 0; i < v.size(); ++i) std::cout << (i ? " " : "") << v[i];
    std::cout << "]" << std::endl;
}
}  // namespace

int main() {
    // `std::sort` operates on any random-access iterator range `[first, last)`
    // using `operator<` by default.
    std::vector<std::string> strs{"c", "a", "b"};
    std::sort(strs.begin(), strs.end());
    print("Strings:", strs);

    std::vector<int> ints{7, 2, 4};
    std::sort(ints.begin(), ints.end());
    print("Ints:  ", ints);

    // `std::is_sorted` checks whether a range is already in non-decreasing order.
    std::cout << "Sorted:  " << std::boolalpha
              << std::is_sorted(ints.begin(), ints.end()) << std::endl;

    // Because `std::sort` takes iterators, sorting a sub-range requires no
    // extra slice view or API.
    std::vector<int> big{5, 4, 3, 2, 1};
    std::sort(big.begin() + 1, big.begin() + 4);
    print("partial:", big);
}
