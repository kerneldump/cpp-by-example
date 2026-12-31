// C++ defines methods inside the `struct` or `class` body, accessing fields
// through the implicit `this` pointer rather than an explicit Go receiver.
#include <iostream>

struct rect {
    int width, height;

    // Non-`const` member functions can mutate `*this`, analogous to Go's
    // pointer receiver `func (r *rect) scale(factor int)`.
    void scale(int factor) {
        width *= factor;
        height *= factor;
    }

    // `const` member functions promise not to modify the object — avoiding
    // the copy overhead of a Go value receiver while enforcing read-only access.
    int area() const { return width * height; }
    int perim() const { return 2 * width + 2 * height; }

    // Returning a modified copy explicitly models a non-mutating transform.
    rect scaled(int factor) const {
        rect copy = *this;
        copy.width *= factor;
        copy.height *= factor;
        return copy;
    }
};

int main() {
    rect r{10, 5};
    std::cout << "area:  " << r.area() << std::endl;
    std::cout << "perim: " << r.perim() << std::endl;

    r.scale(2);
    std::cout << "after scale(2): " << r.width << "," << r.height << std::endl;

    rect big = r.scaled(3);
    std::cout << "scaled copy: " << big.width << "," << big.height
              << " (original still " << r.width << "," << r.height << ")"
              << std::endl;
}
