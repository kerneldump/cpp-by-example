// SORTING BY FUNCTIONS — the gobyexample "Sorting by Functions" page:
// slices.SortFunc(fruits, lenCmp) with cmp.Compare(len,len), and the
// Person slice sorted by age.

// std::sort is the whole story — the port that needs care: Go's
// comparator returns int (three-way, cmp.Compare), C++'s takes bool
// a < b (STRICT WEAK ORDERING) — get it wrong and it's UNDEFINED
// BEHAVIOR, not a wrong order. That single difference is this topic
// (plain slices.Sort is the Sorting topic; both use std::sort/Go's
// slices.Sort — introsort vs pdqsort, both in place, neither stable).
#include <algorithm>
#include <functional>          // std::less (the cmp.Compare equivalent)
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
    // Go:   lenCmp := func(a, b string) int { return cmp.Compare(len(a), len(b)) }
    //       slices.SortFunc(fruits, lenCmp)
    // Go's cmp.Compare(a,b) → -1/0/+1. C++ wants "is a STRICTLY before b":
    std::vector<std::string> fruits{"peach", "banana", "kiwi"};
    std::sort(fruits.begin(), fruits.end(),
              [](const std::string& a, const std::string& b) {
                  return a.size() < b.size();    // cmp.Compare(len,len)<0
              });                                // NOT <= — see below
    print("", fruits);                           // [kiwi peach banana]

    // The strict-weak-ordering contract, in one paragraph you will
    // eventually need in anger: comp(a,a) must be false (irreflexive —
    // hence <= is WRONG and UB), comp(a,b)&&comp(b,c) → comp(a,c)
    // (transitive). Go's int comparator can't lie this way — sign<0 is
    // automatically strict. C++'s bool comparator lets you write
    // `return a.size() <= b.size()`, which compiles, "works" on small
    // inputs, and corrupts sort internals on bigger ones. The famous
    // stackoverflow.com/q/9023243 (billions of views class): "std::sort
    // crash with <= comparator". Go structurally cannot have this bug.
    std::vector<int> check{3, 1, 2};
    // std::sort(check.begin(), check.end(), [](int a, int b){ return a <= b; });
    //  // ^ UNDEFINED — the crash the Go programmer cannot predict

    // Go:   type Person struct { name string; age int }
    //       slices.SortFunc(people, func(a, b Person) int {
    //           return cmp.Compare(a.age, b.age) })
    struct Person {
        std::string name;
        int age;
    };
    std::vector<Person> people{{"Jax", 37}, {"TJ", 25}, {"Alex", 72}};
    std::sort(people.begin(), people.end(),
              [](const Person& a, const Person& b) { return a.age < b.age; });
    std::cout << "[";                            // [{TJ 25} {Jax 37} {Alex 72}]
    for (size_t i = 0; i < people.size(); ++i)
        std::cout << (i ? " " : "") << "{" << people[i].name << " "
                  << people[i].age << "}";
    std::cout << "]" << std::endl;

    // The tie-breaking gap: Go's slices.Sort is STABLE-adjacent? No —
    // neither is stable by default (slices.SortStableFunc / std::stable_sort
    // both exist for that). And "compare by age, then name" in Go nests
    // cmp.Compare calls; C++'s spelling:
    std::sort(people.begin(), people.end(), [](const Person& a, const Person& b) {
        if (a.age != b.age) return a.age < b.age;
        return a.name < b.name;                  // tie-break: the manual
    });                                          //   cmp.Or of Go 1.22
    // (C++20 gives cmp.Compare(a.age,b.age) < 0 || (== 0 && cmp.Compare(
    //  a.name,b.name) < 0) — or std::tie-style tuples pre-20:
    //  std::make_tuple(a.age,a.name) < make_tuple(...) — tuple compare IS
    //  Go's cmp.Or chain, and it predates Go's by two decades.)
    print("by age,name:", [&] {                  // [{TJ 25} {Jax 37} {Alex 72}]
        std::vector<std::string> s;
        for (auto& p : people) s.push_back(p.name + "/" + std::to_string(p.age));
        return s;
    }());

    // std::sort's siblings, all same call shape (begin, end, [cmp]):
    //   partial_sort   — "top K" (Go: slices no equivalent, use heap)
    //   nth_element    — quickselect O(n) (Go: none)
    //   stable_sort    — preserves equal-element order (slices.SortStable)
    // C++'s sorting toolbox is WIDER than Go's here; the one Go feature
    // with no stdlib port is slices.SortFunc's type safety via generics —
    // C++'s is via templates, which are stricter (monomorphized per type,
    // so zero call overhead — Go's SortFunc runs one function over any
    // slice; C++'s compiles a separate sort for every element type).
}
