// C++ offers two standard associative maps: `std::unordered_map` (hash table,
// `O(1)` average lookup like Go's `map`) and `std::map` (sorted red-black tree,
// `O(log n)`).
#include <iostream>
#include <map>
#include <string>
#include <unordered_map>

// Copy through `std::map` when printing so keys appear in sorted order,
// matching Go 1.12+'s deterministic `fmt.Println(m)` formatting.
template <typename M>
void printMap(const std::string& label, const M& m) {
    std::map<typename M::key_type, typename M::mapped_type> sorted(m.begin(), m.end());
    std::cout << label << " {";
    bool first = true;
    for (const auto& [k, v] : sorted) {
        if (!first) std::cout << ", ";
        std::cout << "\"" << k << "\":" << v;
        first = false;
    }
    std::cout << "}" << std::endl;
}

int main() {
    // Unlike Go, a default-constructed `unordered_map` is immediately writable
    // without `make()`.
    std::unordered_map<std::string, int> m;
    m["k1"] = 7;
    m["k2"] = 13;
    printMap("map:", m);

    // Key caveat: reading a missing key with `m["k3"]` value-initializes (`0`)
    // AND inserts `"k3"` into the map, whereas Go returns `0` without mutating
    // the map. Use `find()` or `at()` for non-inserting reads.
    std::cout << "v1: " << m["k1"] << std::endl;
    std::cout << "v3: " << m["k3"] << std::endl;
    std::cout << "len: " << m.size() << std::endl;

    // `erase` and `clear` mirror Go's `delete(m, k)` and `clear(m)`.
    m.erase("k2");
    printMap("map:", m);

    m.clear();
    printMap("map:", m);

    // Check key presence without inserting via `count()` or `find() != end()`
    // (C++20 adds `m.contains("k2")`).
    std::cout << "prs: " << std::boolalpha << (m.count("k2") == 1) << std::endl;

    // Brace initializers construct a map literal, and `operator==` compares two
    // maps element-by-element like `maps.Equal`.
    std::unordered_map<std::string, int> n{{"foo", 1}, {"bar", 2}};
    printMap("map:", n);

    std::unordered_map<std::string, int> n2{{"foo", 1}, {"bar", 2}};
    if (n == n2) std::cout << "n == n2" << std::endl;
}
