// SORTING — the gobyexample "Sorting" page: slices.Sort on []string
// and []int, slices.IsSorted.

// std::sort (<algorithm>) does both in one call each. The interesting
// port notes are about WHAT sort it is and WHEN in-place surprises:
//   - Go's slices.Sort: pdqsort (pattern-defeating quicksort)
//   - std::sort:        introsort (quicksort + heapsort fallback)
//   - both O(n log n) worst case, both IN PLACE, neither stable.
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

namespace {
template <typename T>
void print(const std::string& label, const std::vector<T>& v) {   // [a b c]
    std::cout << label << " [";
    for (size_t i = 0; i < v.size(); ++i) std::cout << (i ? " " : "") << v[i];
    std::cout << "]" << std::endl;
}
}  // namespace

int main() {
    // Go:   strs := []string{"c", "a", "b"};  slices.Sort(strs)
    std::vector<std::string> strs{"c", "a", "b"};
    std::sort(strs.begin(), strs.end());         // sort the RANGE [first,
    print("Strings:", strs);                     // Strings: [a b c]   last) —
                                                 // Go sorts the whole slice;
                                                 // C++ sorts a half-open
                                                 // range: same call, and
                                                 // sorting s[1:] is free
    // Go:   ints := []int{7, 2, 4};  slices.Sort(ints)
    std::vector<int> ints{7, 2, 4};
    std::sort(ints.begin(), ints.end());
    print("Ints:  ", ints);                      // Ints:    [2 4 7]
    // (operator< does the comparing in both languages: strings sort
    //  BYTE-wise in C++ — Go's < on strings is byte-wise too, so "Apple"
    //  < "apple" in both; neither gives you the "human" collation you
    //  might expect — that's ICU territory in both languages.)

    // Go:   s := slices.IsSorted(ints)           → true
    std::cout << "Sorted:  " << std::boolalpha
              << std::is_sorted(ints.begin(), ints.end()) << std::endl;

    // Before Go 1.21, "sorting a slice" meant sort.Strings (interface{}
    // dance). The slices package fixed the ergonomics; C++ got it right
    // in 1998 BECAUSE iterators made "the range" the universal unit.
    // That design choice pays out here: partial sorts need no new API.
    std::vector<int> big{5, 4, 3, 2, 1};
    std::sort(big.begin() + 1, big.begin() + 4); // sort ONLY positions 1..3
    print("partial:", big);                       // [5 2 3 4 1] — the range
                                                 // idea Go never needed to
                                                 // expose
    // Stability, both languages: default sort does NOT preserve equal
    // elements' original order. Need it? Go: slices.SortStableFunc;
    // C++: std::stable_sort (same call shape; O(n log n) with extra
    // memory — same tradeoff on both sides).
    //
    // Sort a vector of structs? Keep reading — that's the
    // SortingByFunctions topic (the comparator is where the languages
    // really differ: int three-way vs bool strict-weak).
}
