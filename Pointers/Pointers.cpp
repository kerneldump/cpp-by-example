// C++ supports pointers, allowing you to pass references to values and
// records within your program. Unlike Go, C++ has no garbage collector:
// stack lifetimes, heap allocation, and references are explicit.
#include <iostream>
#include <memory>

// We'll contrast two functions: `zeroval` and `zeroptr`. `zeroval` has
// an `int` parameter, so arguments are passed to it by value. Modifying
// the local copy has no effect on the caller (`(void)ival` silences the
// compiler's unused-but-set warning).
void zeroval(int ival) {
    ival = 0;
    (void)ival;
}

// `zeroptr` in contrast takes an `int*` pointer and dereferences it with
// `*iptr` to assign a new value at that memory address.
void zeroptr(int* iptr) {
    *iptr = 0;
}

int main() {
    int i = 1;
    std::cout << "initial: " << i << std::endl;

    zeroval(i);
    std::cout << "zeroval: " << i << std::endl;

    // The `&i` syntax gives the memory address of `i`, i.e. a pointer
    // to `i`, just as in Go.
    zeroptr(&i);
    std::cout << "zeroptr: " << i << std::endl;

    // Pointers can be printed directly; `ostream` formats addresses in
    // hexadecimal.
    std::cout << "pointer: " << &i << std::endl;

    // C++ also has references (`int&`): non-null aliases that cannot be
    // reseated and dereference automatically. Idiomatic C++ prefers
    // references over raw pointers unless nullability or reseating is needed.
    auto zeroRef = [](int& r) { r = 0; };
    int j = 5;
    zeroRef(j);
    std::cout << "zeroRef: " << j << std::endl;

    // Bare `new` allocates on the heap like Go's `new(T)`, but without
    // garbage collection every `new` requires a matching `delete`.
    int* leaky = new int(42);
    std::cout << "value at *p: " << *leaky << std::endl;
    zeroptr(leaky);
    std::cout << "value at *p: " << *leaky << std::endl;
    delete leaky;

    // Modern C++ uses smart pointers such as `std::unique_ptr`, which
    // free the heap allocation automatically when leaving scope; `.get()`
    // borrows a non-owning raw pointer when calling functions like `zeroptr`.
    auto p = std::make_unique<int>(42);
    std::cout << "unique_ptr: " << *p << std::endl;
    zeroptr(p.get());
    std::cout << "unique_ptr: " << *p << std::endl;

    // Unlike Go, where escape analysis moves a local variable to the heap
    // automatically if its address outlives the scope, a C++ pointer to a
    // dead stack variable dangles and dereferencing it is undefined behavior.
    int* dangling = nullptr;
    {
        int temp = 7;
        dangling = &temp;
    }
    // std::cout << *dangling;  // undefined behavior: temp's lifetime ended
    (void)dangling;

    // `nullptr` is C++'s typed null pointer (analogous to Go's `nil`).
    // Dereferencing `nullptr` is undefined behavior rather than a runtime panic.
    int* np = nullptr;
    std::cout << "is null: " << std::boolalpha << (np == nullptr) << std::endl;
}
