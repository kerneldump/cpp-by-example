// INTERFACES — the gobyexample "Interfaces" page (geometry interface,
// rect/circle implementing it, measure(detectCircle) with type assertion).

// Go interfaces are SATISFIED IMPLICITLY: rect never says "I implement
// geometry" — having the methods is enough. C++'s version is the
// ABSTRACT BASE CLASS, and you must say so OUT LOUD (`: geometry`).
// The implicit/explicit divide is the single biggest Go-vs-C++ design
// philosophy difference: Go prefers "looks like it = is it" (like duck
// typing); C++ prefers "name the relationship".
#include <cmath>
#include <iostream>

// Go:   type geometry interface { area() float64; perim() float64 }
// C++:  an abstract class — pure virtual (= 0) members. `virtual` is
// the word that makes the method DYNAMIC (dispatched at runtime by the
// vtable, like Go's interface method table); non-virtual member
// functions call directly, which Go has no way to express.
class geometry {
public:
    virtual ~geometry() = default;   // THE C++ TAX, NON-NEGOTIABLE:
    // deleting through a base pointer without a virtual destructor is
    // UNDEFINED BEHAVIOR. Go has no such footgun (garbage collector).
    // Rule of memory: any class with virtual functions gets a virtual
    // destructor. Always. No exceptions.
    virtual double area() const = 0;
    virtual double perim() const = 0;   // const = "doesn't mutate" —
    // Go can't express this; C++ checks it (calling non-const methods
    // on a const geometry& is a compile error).
};

// Go:   type rect struct { width, height float64 } + method sets.
struct rect : geometry {
    rect(double w, double h) : width(w), height(h) {}
    double width, height;
    double area() const override { return width * height; }
    double perim() const override { return 2 * width + 2 * height; }
    // `override` is a CHECK (a typo'd signature fails the build —
    // Go would silently NOT implement the interface until something
    // tried to assign it; C++ catches it at the method itself).
};

// ISO C++17 <cmath> does NOT guarantee POSIX's M_PI (C++20 finally
// added std::numbers::pi in <numbers>), so define a portable constant:
constexpr double kPi = 3.14159265358979323846;

struct circle : geometry {
    circle(double r) : radius(r) {}
    double radius;
    double area() const override { return kPi * radius * radius; }
    double perim() const override { return 2 * kPi * radius; }
};

// Go:   fmt.Println(g) — prints {3 4} via REFLECTION; every type is
// printable for free. C++ has no reflection: to make `<< g` work you
// write an operator<< — opt-in printing, the same tradeoff as above.
std::ostream& operator<<(std::ostream& os, const geometry& g) {
    return os << "{area: " << g.area() << ", perim: " << g.perim() << "}";
}

// Go:   func measure(g geometry) { ... } — accepts any implementer.
// C++:  a reference to the base class; passing BY VALUE would SLICE
// (copy only the geometry part, lose rect!) — Go's interface values
// can't slice, the nearest C++ disease. const& = "give me any geometry".
void measure(const geometry& g) {
    std::cout << g << std::endl;             // uses operator<< above
    std::cout << g.area() << std::endl;      // dynamic dispatch (vtable)
    std::cout << g.perim() << std::endl;
}

int main() {
    rect r{3.0, 4.0};                    // ctor needed — with virtuals
    circle c{5.0};                       //   a class isn't brace-agg-initable

    measure(r);   // Go's measure(g geometry) accepts rect: implicit
    measure(c);   // satisfaction vs C++'s ": geometry" declaration.

    // Go:   if c, ok := g.(circle) { ... }   — TYPE ASSERTION.
    // C++'s equivalent: dynamic_cast (the only runtime type check
    // stdlib gives; RTTI, a bit slower than Go's — Go's assertion
    // compares a type pointer).
    geometry* g = &c;
    if (circle* cp = dynamic_cast<circle*>(g))       // g.(circle)
        std::cout << "circle detected! radius " << cp->radius << std::endl;
    else
        std::cout << "not a circle" << std::endl;
    // virtual_cast (GSL) and visitation over std::variant are the
    // modern-C++ alternatives that AVOID dynamic_cast entirely —
    // closer to Go's speed, less dynamic than Go's interface.

    // The hierarchy trade in one line: Go interfaces = free, implicit,
    // reflection-printed, GC'd. C++ = declared, override-checked,
    // operator<<-required, virtual-dtor-required. Same POWER; the C++
    // price is boilerplate, the C++ prize is knowing exactly what's
    // dispatching where.
}
