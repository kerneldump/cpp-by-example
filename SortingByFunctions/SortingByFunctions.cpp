// Custom sorting in C++ passes a binary predicate `comp(a, b)` returning `true`
// when `a` is strictly less than `b`, in contrast to Go's three-way `int`
// comparator (`cmp.Compare`).
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

namespace {
template <typename T>
void print(const std::string& label, const std::vector<T>& v) {
    if (!label.empty()) std::cout << label << " ";
    std::cout << "[";
    for (size_t i = 0; i < v.size(); ++i) std::cout << (i ? " " : "") << v[i];
    std::cout << "]" << std::endl;
}
}  // namespace

int main() {
    // Sort strings by length. The comparator must impose a strict weak ordering
    // (`comp(a, a)` must be `false` — passing `<=` instead of `<` is undefined
    // behavior in `std::sort`).
    std::vector<std::string> fruits{"peach", "banana", "kiwi"};
    std::sort(fruits.begin(), fruits.end(),
              [](const std::string& a, const std::string& b) {
                  return a.size() < b.size();
              });
    print("", fruits);

    // Sort custom structs by field (`a.age < b.age`).
    struct Person {
        std::string name;
        int age;
    };
    std::vector<Person> people{{"Jax", 37}, {"TJ", 25}, {"Alex", 72}};
    std::sort(people.begin(), people.end(),
              [](const Person& a, const Person& b) { return a.age < b.age; });
    std::cout << "[";
    for (size_t i = 0; i < people.size(); ++i)
        std::cout << (i ? " " : "") << "{" << people[i].name << " "
                  << people[i].age << "}";
    std::cout << "]" << std::endl;

    // Multi-key tie-breaking compares the secondary field when primary fields
    // are equal (or compares `std::tie(a.age, a.name) < std::tie(b.age, b.name)`).
    std::sort(people.begin(), people.end(), [](const Person& a, const Person& b) {
        if (a.age != b.age) return a.age < b.age;
        return a.name < b.name;
    });
    print("by age,name:", [&] {
        std::vector<std::string> s;
        for (auto& p : people) s.push_back(p.name + "/" + std::to_string(p.age));
        return s;
    }());
}
