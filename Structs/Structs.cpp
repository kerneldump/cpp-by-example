// C++ structs group typed fields into records, much like Go's structs.
// Unlike Go, C++ structs can declare member functions inline, default-copy
// their fields deeply, and manage heap lifetime explicitly without escape
// analysis.
#include <iostream>
#include <string>

// This `Person` struct type has `name` and `age` fields. Default member
// initializers (`age = 0`) give omitted trailing fields a deterministic
// zero value.
struct Person {
    std::string name;
    int age = 0;
};

// Go's `fmt.Println` formats structs via reflection; in C++ we provide
// `operator<<` overloads for values and pointers to match `{Bob 20}` and
// `&{Ann 40}`.
std::ostream& operator<<(std::ostream& os, const Person& p) {
    return os << "{" << p.name << " " << p.age << "}";
}
std::ostream& operator<<(std::ostream& os, const Person* p) {
    return os << "&" << *p;
}

// `newPerson` constructs a new `Person` on the heap. In Go, returning `&p`
// escapes a local variable automatically; in C++, heap allocation must be
// requested explicitly (and in production code, returned as `std::unique_ptr`).
Person* newPerson(const std::string& name) {
    return new Person{name, 42};
}

int main() {
    // Aggregate initialization fills fields positionally in C++17
    // (C++20 adds `.name = "Alice"` designated initializers). Omitted
    // trailing fields use their default initializer (`age = 0`).
    std::cout << Person{"Bob", 20} << std::endl;
    std::cout << Person{"Alice", 30} << std::endl;
    std::cout << Person{"Fred"} << std::endl;

    // An `&` prefix yields a pointer to an lvalue struct variable
    // (C++ forbids taking the address of a temporary `&Person{...}`).
    Person ann{"Ann", 40};
    std::cout << &ann << std::endl;

    // Heap-allocated structs constructed via `new` must be released with
    // `delete` when owned via a raw pointer.
    Person* jon = newPerson("Jon");
    std::cout << jon << std::endl;
    delete jon;

    // Access struct fields with a dot.
    Person s{"Sean", 50};
    std::cout << s.name << std::endl;
    s.age = 51;
    std::cout << s << std::endl;

    // Pointers to structs use `->` instead of Go's auto-dereferencing dot.
    Person* sp = &s;
    sp->age = 52;
    std::cout << sp->age << std::endl;

    // Where Go supports anonymous struct literals, idiomatic C++ declares
    // a small function-local struct type.
    struct Dog { std::string name; bool isGood; };
    Dog dog{"Rex", true};
    std::cout << "{" << dog.name << " " << std::boolalpha << dog.isGood
              << "}" << std::endl;

    // Struct assignment copies value members (such as `std::string` and
    // `std::vector`) deeply rather than sharing backing storage.
    Person s2 = s;
    s2.name = "Other";
    std::cout << s.name << " vs " << s2.name << std::endl;
}
