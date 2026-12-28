// METHODS — the gobyexample "Methods" page (rect with a pointer-receiver
// area() and a value-receiver perim(), called via value and pointer).

// Go:   func (r *rect) area() int { ... }      — pointer receiver
//       func (r rect) perim() int { ... }      — value receiver
//       rp := &r; rp.area()                    — Go auto-addresses
// The RECEIVER is C++'s `this` pointer, but Go makes it an explicit,
// nameable parameter and AUTO-CONVERTS between value and pointer calls
// (r.area() works whether r is a rect or *rect — C++ makes you write it).
#include <iostream>

struct rect {
    int width, height;

    // Pointer-receiver analogue: a MUTATING method. Go's pointer
    // receiver means "operate on the original"; C++ says it two ways:
    // (a) non-const member + this->, (b) explicit reference parameter.
    // We use (a) — the C++ norm.
    void scale(int factor) {                 // func (r *rect) scale(...)
        width *= factor;                     //   r.width *= factor
        height *= factor;
    }

    // const member function ≈ a "value receiver that only reads": the
    // compiler FORBIDS mutation. Go's value receiver copies instead of
    // promising; C++ passes a const reference (cheaper than a copy,
    // enforced by types). Go copies 16 bytes; C++ const& copies nothing.
    int area() const { return width * height; }
    int perim() const { return 2 * width + 2 * height; }

    // THE value-receiver gotcha, ported faithfully: a method that takes
    // a COPY of the object. In Go, func (r rect) scaleVal(f int) mutating
    // r SILENTLY does nothing to the caller; in C++ the same "pass the
    // object by value" is visible in the signature — the gotcha can't
    // hide. (C++ has no by-value `this`; you'd write rect scaled(int) const.)
    rect scaled(int factor) const {          // a "value receiver" method
        rect copy = *this;                   //   — copy on entry, like
        copy.width *= factor;                //     Go's value receiver
        copy.height *= factor;
        return copy;                         // original untouched
    }
};

int main() {
    rect r{10, 5};

    // Go:   r.area() / rp := &r; rp.area()
    // C++:  one syntax for both — the member function works on the
    // object; &r is only needed for the things Go's & unlocks (storing,
    // sharing, polymorphism). Note there's no r.area vs (*rp).area
    // distinction for ordinary methods — C++ auto-derefs operator. too.
    std::cout << "area:  " << r.area() << std::endl;     // 50
    std::cout << "perim: " << r.perim() << std::endl;    // 30

    // The pointer-receiver DEMO: mutation reaches the original —
    // because it IS the original (this == &r under the hood).
    r.scale(2);                                  // Go: r.scale(2) via *rect
    std::cout << "after scale(2): " << r.width << "," << r.height
              << std::endl;                      // 20,10

    // The value-receiver DEMO: "method on a copy" leaves r alone.
    rect big = r.scaled(3);
    std::cout << "scaled copy: " << big.width << "," << big.height
              << " (original still " << r.width << "," << r.height << ")"
              << std::endl;

    // Go methods live OUTSIDE the type (func (r rect) x() at file
    // scope); C++ members live INSIDE the braces — C++ can't "reopen"
    // a struct to add methods (no categories/extensions like Swift or
    // Go's own trick of methods in any file of the package). This is
    // why C++ helpers like std::erase_if are free functions: the
    // "methods you can't add" pattern, Go does natively.
}
