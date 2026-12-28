// STRUCT EMBEDDING — the gobyexample "Struct Embedding" page:
// container embeds base (gets num + describe() "for free"), and the
// local interface `describer` that container satisfies implicitly.

// Go embedding is neither inheritance nor composition — it's
// FIELD FLATTENING with method promotion. C++'s closest port is public
// inheritance; the REAL divergence is the interface: Go's implicit
// satisfaction has no C++ equivalent — you must INHERIT the abstract
// class (nominal typing), and THAT is this topic's headline.
#include <iostream>
#include <string>

// Go:   type base struct { num int }
//       func (b base) describe() string { … }
struct Base {
    int num = 0;
    // NOTE: describe is NOT virtual and there is no virtual dtor —
    // Base is not used as a polymorphic base (nobody deletes through
    // Base*). Go methods aren't virtual at all: an embedded method is
    // a STATIC call that name lookup happens to find through the
    // embedding — Go's "promotion" is compile-time name flattening.
    std::string describe() const {
        return "base with num=" + std::to_string(num);
    }
};

// Go:   type container struct { base; str string }   — EMBEDDED (no name)
// C++ port: public inheritance. co.num resolves through the base class
// EXACTLY like Go's field promotion, and co.Base::num names it
// explicitly just like Go's co.base.num.
struct Container : Base {
    std::string str;
};
// (Aggregate init Container{{1}, "x"}: brace the BASE first — the one
//  syntactic tax inheritance charges that embedding doesn't.)

// Go:   type describer interface { describe() string }
//       var d describer = co                       — IMPLICITLY satisfied
struct Describer {
    virtual ~Describer() = default;                // (interface = abstract
    virtual std::string describe() const = 0;      //  class; virtual dtor
};                                                 //  so deletes via it are OK)

// The interface moment in C++: assignability needs the base DECLARED.
// And watch — inheriting BOTH Base and Describer gives TWO describe()
// members; name lookup finds both = AMBIGUITY (C++'s version of Go's
// "depth tie = undefined" rule). The fix is the line Go never asks
// for: forward it yourself:
struct NamedContainer : Base, Describer {
    std::string str;
    NamedContainer(int num, std::string s) : str(std::move(s)) {
        this->num = num;                           // (aggregate init is gone:
    }                                              //  a class with VIRTUAL
    std::string describe() const override {        //  bases isn't an aggregate
        return Base::describe();                   //  — brace-init your own
    }                                              //  tie-break constructor)
};    //  Go's depth rule applies

int main() {
    // Go:   co := container{base: base{num: 1}, str: "some name"}
    Container co{{/*Base::num*/ 1}, "some name"};

    // Go:   fmt.Printf("co={num: %v, str: %v}\n", co.num, co.str)
    std::cout << "co={num: " << co.num << ", str: " << co.str << "}" << std::endl;
    // Go:   fmt.Println("also num:", co.base.num)
    std::cout << "also num: " << co.Base::num << std::endl;   // qualified
    // Go:   fmt.Println("describe:", co.describe()) — PROMOTED method:
    std::cout << "describe: " << co.describe() << std::endl;  // base with num=1

    // Go:   var d describer = co   (compiles — co HAS the method)
    NamedContainer nc{1, "some name"};            // …the C++ port must
    Describer* d = &nc;                            // DECLARE `: Describer`
    std::cout << "describer: " << d->describe() << std::endl;
    // Same call, one extra inheritance clause in the type. That is
    // STRUCTURAL typing (Go: you satisfy interfaces by existing) vs
    // NOMINAL typing (C++: you satisfy them by declaring it) — the
    // deepest type-system difference between the languages, and
    // embedding is where Go makes it visible.

    // Port B (no multiple inheritance — "composition over inheritance",
    // what pre-C++11 codebases and most style guides mandate):
    struct Composed {
        Base base;                                 // NOT flattened: you
        std::string str;                           //  see the field always
        std::string describe() const { return base.describe(); }
    };
    Composed c{{1}, "some name"};
    std::cout << "composed: " << c.describe() << std::endl;
    // Go's embedding IS Port B with the boilerplate automated. C++
    // never automated it — because the automation is exactly what
    // hides the is-a promise reviewers (and the Liskov rule) want
    // written down.

    // Rule-by-rule the embedding semantics you can now judge:
    //   promote through any depth   → C++ walks base lists the same way;
    //     tie = ambiguous in both      tie = COMPILE ERROR (louder, good)
    //   promoted method carries the  → identical: `this` in Base::describe
    //     embedded receiver              is the Base subobject, always
    //   interface satisfaction free   → NEVER free in C++ — the : Describer
    //                                      clause is the price of no GC-
    //                                      era duck typing
    //   co.base.num qualification     → co.Base::num, same idea
}
