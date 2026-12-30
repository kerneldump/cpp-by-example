// POINTERS — the gobyexample "Pointers" page: zeroval(ival int) vs
// zeroptr(iptr *int), &i, new(42).

// Go pointers were their first C++ lesson: safe-ish, GC'd, sometimes
// heap (escape analysis decides). C++ pointers are the ORIGINAL:
// no GC, no nil-check charity, and YOU decide heap-or-stack. The
// example is identical until the last third, where the languages part
// ways — which is exactly how this port reads.
#include <iostream>
#include <memory>

// Go:   func zeroval(ival int) { ival = 0 }
// Pass by VALUE: the parameter is a copy; the caller never sees it.
// Shared truth: Go and C++ are both pass-by-value languages (Go's
// "Go is pass-by-value" FAQ exists for the same confusion this
// example fights).
void zeroval(int ival) { ival = 0; (void)ival; }  // GCC's -Wunused-but-set-
                                                 //   parameter FLAGS this
                                                 //   function for exactly the
                                                 //   Go lesson (assignment to
                                                 //   a copy is pointless) —
                                                 //   (void) muzzles it

// Go:   func zeroptr(iptr *int) { *iptr = 0 }
// Same in C++ — * and & are literally the same operators, same look:
void zeroptr(int* iptr) { *iptr = 0; }      // dereference, assign

int main() {
    int i = 1;
    std::cout << "initial: " << i << std::endl;      // 1

    zeroval(i);
    std::cout << "zeroval: " << i << std::endl;      // 1 (the copy died)

    zeroptr(&i);                                     // &i = ADDRESS of i
    std::cout << "zeroptr: " << i << std::endl;      // 0

    // Go:   fmt.Println("pointer:", &i)  → 0xc0000140a8 (GC hides where)
    std::cout << "pointer: " << &i << std::endl;     // 0x7ffc... (same idea;
                                                     //   C++ prints addresses
                                                     //   the same way)

    // The pointer's gentler sibling, which Go HAS but hides: REFERENCES.
    // Reference = pointer that can't be null, can't be reseated, and
    // auto-derefs. C++ idiom: pass by reference unless you need
    // optionality (then pointer or optional<ref>):
    auto zeroRef = [](int& r) { r = 0; };             // func zero(r *int)? No:
    int j = 5;                                        // Go has no reference
    zeroRef(j);                                       // type — pointer is all
    std::cout << "zeroRef: " << j << std::endl;       // 0

    // Go:   p := new(42) ... *p
    // Go's new(T) allocates zeroed T — here new(42) is "an *int to 42"
    // (Go 1.26 syntax). C++'s bare new is the ancestor — and it is a
    // MEMORY-LEAK MACHINE: no GC, so delete is mandatory:
    int* leaky = new int(42);                          // new(T) exists but...
    std::cout << "value at *p: " << *leaky << std::endl;   // 42
    zeroptr(leaky);
    std::cout << "value at *p: " << *leaky << std::endl;   // 0
    delete leaky;                                      // ...this MUST happen.
    // Modern C++ bans bare new/delete in application code:
    auto p = std::make_unique<int>(42);                // THE answer: unique_ptr
    std::cout << "unique_ptr: " << *p << std::endl;    // 42 — auto-delete at
    zeroptr(p.get());                                  //   scope exit; .get()
    std::cout << "unique_ptr: " << *p << std::endl;    // 0    = raw pointer view

    // The THREE-WAY pointer truth Go papers over ("Go is pass by value,
    // pointers are references" — sort of):
    //   Go:     *T may be stack OR heap (escape analysis, invisible)
    //   C++:    T* points wherever you put T; &local works but DANGLES
    //           when the local dies — the #1 C++ crash class. Go's
    //           &local that escapes → heap → always valid. THAT is the
    //           safety Go sells; C++ gives you the rope.
    int* dangling;                                     // compiles FINE:
    { int temp = 7; dangling = &temp; }                // temp dies HERE...
    // std::cout << *dangling;                          // ...UB (maybe 7, maybe
                                                       //   crash). Go cannot
                                                       //   express this bug.
    (void)dangling;                                    // silence "unused"

    // nil vs nullptr: same word's meaning, different safety —
    // dereferencing nil in GO panics (clean runtime error, message);
    // dereferencing nullptr in C++ is UNDEFINED BEHAVIOR: usually
    // SIGSEGV, sometimes silence, no promise. nullptr (C++11) at least
    // isn't an integer 0 that invites int-vs-pointer confusion.
    int* np = nullptr;                                 // nil, spelled nullptr
    std::cout << "is null: " << std::boolalpha << (np == nullptr) << std::endl;   // if np != nil {...}
}
