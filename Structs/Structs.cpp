// STRUCTS — the gobyexample "Structs" page: person{name,age},
// positional/named literals, &person{...}, newPerson (escapes to heap),
// value vs pointer mutation, anonymous struct.

// C++ struct ≈ Go struct with the gloves off: methods live INSIDE,
// no escaping (YOU allocate), and copies are deep-by-default (no
// "value copy shares the map" footgun because there are no reference-
// semantics members). The output formats mirror Go's {Bob 20} via
// operator<< — the idiom fmt.Printf("%v") gets for free.
#include <iostream>
#include <memory>
#include <string>

// Go:   type person struct { name string; age int }
struct Person {                       // struct is PUBLIC by default
    std::string name;                 // (class is private — the only
    int age = 0;                      //  struct/class difference);
                                      //  = 0 default = Go's zero value
    // Go attaches methods OUTSIDE the type (func (p person) ...);
    // C++ declares them inside. The Go-lookalike style keeps them out
    // of THIS file's sight — see the Methods topic for the full story.
};

// Go's fmt.Println(person) → {Bob 20}: the stdlib-Go way is reflection;
// the C++ way is an operator<< you write once per type (ADL finds it):
std::ostream& operator<<(std::ostream& os, const Person& p) {
    return os << "{" << p.name << " " << p.age << "}";
}
std::ostream& operator<<(std::ostream& os, const Person* p) {   // &{Ann 40}
    return os << "&" << *p;
}

// Go:   func newPerson(name string) *person { p := person{...}; return &p }
// Go's &p escapes p to the heap AUTOMATICALLY (escape analysis). C++'s
// port must say the allocation out loud — and return its owner:
Person* newPerson(const std::string& name) {
    Person* p = new Person{name, 42};  // new = heap, explicit; the Go
    return p;                          // analog of "return &p". Production:
}                                      // return std::make_unique<Person>(...)
                                       // — see Pointers topic.

int main() {
    std::cout << Person{"Bob", 20} << std::endl;      // {Bob 20} —
                                                       // positional init:
                                                       // SAME as Go
    // Go:   person{name: "Alice", age: 30}            — DESIGNATED
    std::cout << Person{"Alice", 30}                  // initializers. The
              << std::endl;                            // DESIGNATED form
                                                       // Person{.name =
    std::cout << Person{"Fred"}                        // "Alice", .age = 30}
              << std::endl;                            // is C++20 ONLY:
                                                       // clang accepts it
                                                       // under -std=c++17
    Person ann{"Ann", 40};                             // as an extension,
    std::cout << &ann << std::endl;                    // GCC needs -std=
                                                       // c++20 — this repo
                                                       // is C++17, so:
                                                       // positional init.
                                                       // Omitted TRAILING
                                                       // members ("Fred")
                                                       // value-init: age=0
                                                       // like Go's zero
                                                       // value.
                                                       // print the ADDRESS
                                                       // of a real object —
                                                       // &Person{...} on a
                                                       // TEMPORARY is a
                                                       // dangling (error in
                                                       // strict compilers)
    Person* jon = newPerson("Jon");
    std::cout << jon << std::endl;                     // &{Jon 42}
    delete jon;                                        // Go never asks; C++

    Person s{"Sean", 50};
    std::cout << s.name << std::endl;                  // Sean — field access
    s.age = 51;                                        // mutation: same
    std::cout << s << std::endl;                       // {Sean 51}

    Person* sp = &s;                                   // sp := &s — taking the
    sp->age = 52;                                      // address of a LOCAL is
    std::cout << sp->age << std::endl;                 // 52 — fine while it
                                                       // lives; the difference
                                                       // from Go is only WHEN
                                                       // it dies (scope end,
                                                       // not GC's say-so)
    // Go:   dog := struct { name string; isGood bool }{"Rex", true}
    // anonymous struct types: C++ needs a NAME (local struct — scoped to
    // main, invisible outside — the closest port):
    struct Dog { std::string name; bool isGood; };
    Dog dog{"Rex", true};
    std::cout << "{" << dog.name << " " << std::boolalpha << dog.isGood
              << "}" << std::endl;                     // {Rex true}

    // The COPY semantics Go leaves ambiguous (struct with a map/slice
    // field shares backing memory when copied!) don't exist here:
    Person s2 = s;                                     // deep copy: string
    s2.name = "Other";                                 // copies its buffer.
    std::cout << s.name << " vs " << s2.name << std::endl;  // Sean vs Other
    // (Go: copying a struct holding a map ALIASES the map. C++ can too —
    //  raw pointer members — which is why "Rule of Zero: no owning raw
    //  members" is the C++ law Go's GC enforces for you.)
}
