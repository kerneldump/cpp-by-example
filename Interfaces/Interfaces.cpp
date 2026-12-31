// Go interfaces are satisfied implicitly by any type with matching methods.
// C++ expresses interfaces as abstract base classes with pure virtual (`= 0`)
// functions and explicit inheritance (`: geometry`).
#include <cmath>
#include <iostream>

// Every polymorphic base class in C++ needs a `virtual` destructor so deleting
// a derived object through a base pointer has well-defined behavior.
class geometry {
public:
    virtual ~geometry() = default;
    virtual double area() const = 0;
    virtual double perim() const = 0;
};

// `override` asks the compiler to verify that each method signature matches a
// base virtual function.
struct rect : geometry {
    rect(double w, double h) : width(w), height(h) {}
    double width, height;
    double area() const override { return width * height; }
    double perim() const override { return 2 * width + 2 * height; }
};

constexpr double kPi = 3.14159265358979323846;

struct circle : geometry {
    explicit circle(double r) : radius(r) {}
    double radius;
    double area() const override { return kPi * radius * radius; }
    double perim() const override { return 2 * kPi * radius; }
};

std::ostream& operator<<(std::ostream& os, const geometry& g) {
    return os << "{area: " << g.area() << ", perim: " << g.perim() << "}";
}

// Pass polymorphic types by reference (`const geometry&`) or pointer to avoid
// object slicing.
void measure(const geometry& g) {
    std::cout << g << std::endl;
    std::cout << g.area() << std::endl;
    std::cout << g.perim() << std::endl;
}

int main() {
    rect r{3.0, 4.0};
    circle c{5.0};

    measure(r);
    measure(c);

    // `dynamic_cast` performs a runtime type check analogous to Go's
    // `c, ok := g.(circle)` type assertion, returning `nullptr` on mismatch.
    geometry* g = &c;
    if (circle* cp = dynamic_cast<circle*>(g))
        std::cout << "circle detected! radius " << cp->radius << std::endl;
    else
        std::cout << "not a circle" << std::endl;
}
