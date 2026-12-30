// MAPS — the gobyexample "Maps" page (make(map[string]int), zero-value
// reads, delete, clear, the two-value existence check, maps.Equal).

// Go's map is a HASH TABLE (Go's map is literally runtime.hmap). C++
// has TWO choices and picking is a real decision:
//   std::unordered_map — the Go map analogue: O(1), random iteration
//   std::map           — a red-black TREE: O(log n), SORTED iteration
// This port uses unordered_map (the Go one); range-for iteration order
// is therefore unspecified bucket order (Go randomizes range order on
// purpose), while Go's fmt.Println(m) sorts keys since Go 1.12 — so our
// printMap helper copies through std::map for deterministic output.
#include <iostream>
#include <map>
#include <string>
#include <unordered_map>

// Go's fmt.Println(m) prints map[k:v ...] sorted by key. No reflection
// in C++, so printing a container is always BYOB:
template <typename M>
void printMap(const std::string& label, const M& m) {
    std::map<typename M::key_type, typename M::mapped_type> sorted(m.begin(), m.end());
    std::cout << label << " {";
    bool first = true;
    for (const auto& [k, v] : sorted) {        // bindings over sorted pairs
        if (!first) std::cout << ", ";
        std::cout << "\"" << k << "\":" << v;
        first = false;
    }
    std::cout << "}" << std::endl;
}

int main() {
    // Go:   m := make(map[string]int)
    std::unordered_map<std::string, int> m;    // no make() — default ctor

    // Go:   m["k1"] = 7
    m["k1"] = 7;                               // operator[] INSERTS if
    m["k2"] = 13;                              //   missing — EXACTLY Go's

    printMap("map:", m);

    // Go:   v1 := m["k1"]  → 7
    // Go:   v3 := m["k3"]  → 0  (the ZERO VALUE — and crucially,
    // NOT inserted: Go's lookup returns zero without touching the map)
    // C++ diverges HERE: operator[] on a missing key value-initializes
    // (int → 0) AND INSERTS it. This is the single most famous C++
    // map footgun (surprise growth, iterator invalidation, race in
    // concurrent code). At() throws instead if you want strict.
    std::cout << "v1: " << m["k1"] << std::endl;
    std::cout << "v3: " << m["k3"] << std::endl;    // 0 — and k3 now EXISTS

    // Go:   len(m)
    std::cout << "len: " << m.size() << std::endl;

    // Go:   delete(m, "k2")
    m.erase("k2");                             // erase(key) — same no-op
    printMap("map:", m);                       //   if key absent

    // Go:   clear(m)  (Go 1.21)
    m.clear();                                 // pre-2.1: for k := range m
    printMap("map:", m);                       //   { delete(m, k) }

    // Go:   _, prs := m["k2"]  — the TWO-VALUE existence check.
    // operator[] CAN'T do this (it inserts!). The correct check:
    std::cout << "prs: " << std::boolalpha << (m.count("k2") == 1) << std::endl;
    // find() != end() when you need the VALUE too; contains() in C++20
    // is the readable version (yet another "why c++20 pays" marker).

    // Go:   n := map[string]int{"foo": 1, "bar": 2}   — literal
    std::unordered_map<std::string, int> n{{"foo", 1}, {"bar", 2}};
    printMap("map:", n);

    // Go:   maps.Equal(n, n2)
    // C++'s maps.Equal: operator== EXISTS on all std containers
    // (element-wise) — better than Go here: n == n2 just works.
    std::unordered_map<std::string, int> n2{{"foo", 1}, {"bar", 2}};
    if (n == n2) std::cout << "n == n2" << std::endl;

    // What you LOSE vs Go's map: iteration is not randomized (a Go
    // map re-randomizes order each run; C++ fixes you to bucket order —
    // a FEATURE in tests, a non-feature in production), and there's no
    // nil-map "readable but unwritable" state — an empty map is empty.
}
