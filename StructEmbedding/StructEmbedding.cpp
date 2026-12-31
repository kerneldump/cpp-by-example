// Go supports struct embedding for field and method promotion. C++ achieves
// similar member promotion via public inheritance, while interface satisfaction
// remains explicit (nominal) rather than implicit (structural).
#include <iostream>
#include <string>

struct Base {
    int num = 0;
    std::string describe() const {
        return "base with num=" + std::to_string(num);
    }
};

// Publicly inheriting `Base` promotes `num` and `describe()` onto `Container`
// (`co.num` and `co.Base::num` both work, mirroring `co.num` and `co.base.num`).
struct Container : Base {
    std::string str;
};

// Go's `type describer interface { describe() string }` maps to an abstract
// base class with a virtual destructor.
struct Describer {
    virtual ~Describer() = default;
    virtual std::string describe() const = 0;
};

// To use a container polymorphically as a `Describer`, C++ requires inheriting
// `Describer` explicitly and overriding `describe()` to resolve the lookup
// between `Base::describe` and `Describer::describe`.
struct NamedContainer : Base, Describer {
    std::string str;
    NamedContainer(int n, std::string s) : str(std::move(s)) {
        this->num = n;
    }
    std::string describe() const override {
        return Base::describe();
    }
};

int main() {
    // Aggregate initialization braces the `Base` subobject first: `{{1}, "..."}`.
    Container co{{1}, "some name"};
    std::cout << "co={num: " << co.num << ", str: " << co.str << "}" << std::endl;
    std::cout << "also num: " << co.Base::num << std::endl;
    std::cout << "describe: " << co.describe() << std::endl;

    NamedContainer nc{1, "some name"};
    Describer* d = &nc;
    std::cout << "describer: " << d->describe() << std::endl;

    // Alternatively, plain member composition forwards methods explicitly
    // without introducing an inheritance relationship.
    struct Composed {
        Base base;
        std::string str;
        std::string describe() const { return base.describe(); }
    };
    Composed c{{1}, "some name"};
    std::cout << "composed: " << c.describe() << std::endl;
}
