// RANGE OVER BUILT-IN TYPES — the gobyexample "Range Over Built-in
// Types" page: range over slice / (index,value) / map / map-keys / string.

// Go's single `for ... range` keyword covers five shapes; C++ splits
// them across range-for, indices, and structured bindings. The mapping
// is near-perfect — except for the string, where Go decodes CODE POINTS
// and C++ iterates BYTES (the strings-and-runes topic goes deeper).
#include <iostream>
#include <map>
#include <string>
#include <vector>

int main() {
    // Go:   nums := []int{2, 3, 4}; for _, num := range nums { sum += num }
    std::vector<int> nums{2, 3, 4};
    int sum = 0;
    for (int num : nums) sum += num;             // range-for IS `for _, v :=`
    std::cout << "sum: " << sum << std::endl;    // 9

    // Go:   for i, num := range nums { if num == 3 { index: i } }
    // C++'s range-for has NO index slot (Go's blank-identifier symmetry
    // doesn't exist). Three ports, all seen in the wild:
    // (1) manual index — the faithful one:
    for (std::size_t i = 0; i < nums.size(); ++i)
        if (nums[i] == 3) std::cout << "index: " << i << std::endl;
    // (2) pointer arithmetic as the iterator (clever, less read):
    // (3) C++20 std::views::enumerate (ranges) — `for (auto [i, num] :
    //     nums | views::enumerate)` EXACTLY matches Go. The c++20 upsell
    //     again: this topic is enumerate's ad.
    (void)0;

    // Go:   kvs := map[string]string{"a":"apple","b":"banana"}
    //       for k, v := range kvs { fmt.Printf("%s -> %s\n", k, v) }
    // std::map iterates SORTED (tree); unordered_map is the hash/Go one
    // (random order). Go's map order is RANDOMIZED per run — nobody
    // depends on it; sorted output is a testing bonus:
    std::map<std::string, std::string> kvs{{"a", "apple"}, {"b", "banana"}};
    for (const auto& [k, v] : kvs)               // structured bindings over
        std::cout << k << " -> " << v << std::endl;   // pair<const K,V> —
                                                 // THE Go for-k-v port
    // Go:   for k := range kvs { "key:", k }    — keys only:
    for (const auto& [k, v] : kvs) { (void)v;    // no keys()-only view in
        std::cout << "key: " << k << std::endl;  // C++17 maps — bind and
    }                                            // discard (C++20 views::keys)

    // Go:   for i, c := range "go" { fmt.Println(i, c) }
    //       → 0 103 / 1 111  — i = BYTE INDEX, c = RUNE (decoded code point)
    std::string s = "go";
    for (std::size_t i = 0; i < s.size(); ++i)   // BYTES — for "go" (ASCII)
        std::cout << i << " " << static_cast<int>(s[i]) << std::endl;
    // 0 103 / 1 111 (int cast = print the NUMBER, like Go prints runes as
    // code points — a raw char would print 'g' itself)
    std::string emoji = "héllo";                 // é is 2 bytes in UTF-8
    std::cout << "bytes: " << emoji.size() << ", runes would be: 5" << std::endl;
    // (Go's len() is ALSO bytes — Go's range decodes; C++ gives you
    // bytes only, UTF-8 decoding is your job — see StringsAndRunes.)

    // range over ARRAYS ([...]int{1,2,3}): std::array — range-for works
    // identically. range over CHANNELS: no (Go's "drain until closed"
    // needs the receive-ok pattern — next topic). range over INTEGER
    // (Go 1.22: for i := range 10): no stdlib — iota-like loops or
    // C++20 views::iota. The four range forms Go unified, C++ keeps in
    // four different libraries (and two are C++20-only).
    int arr[3] = {1, 2, 3};                      // C array: range-for works
    for (int v : arr) std::cout << v << " ";     //   (begin/end decay trick)
    std::cout << "(array)\n";
}
