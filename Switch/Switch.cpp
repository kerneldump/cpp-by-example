// SWITCH — the gobyexample "Switch" page: value switch, multi-value
// case (Saturday, Sunday), tagless switch (case t.Hour() < 12:), and
// the TYPE switch (switch t := i.(type)).

// C++ switch is the SAME statement Go's is derived from — plus the
// two traps Go was invented to fix: FALLTHROUGH and the type switch.
// (Fallthrough: Go added the break-by-default rule precisely because
// C programmers' #1 bug is forgetting break. You are about to meet it.)
#include <chrono>
#include <cstdio>
#include <ctime>
#include <iostream>
#include <string>
#include <type_traits>
#include <variant>

// Go:   switch t := i.(type) { case bool: …; case int: …; default: … }
// — the TYPE switch, C++'s port is std::variant + std::visit. The
// visitor must be a callable per alternative; the classic glue is an
// "overloaded" pack of lambdas (every C++ codebase has this 3-liner):
template <class... Ts>
struct Overloaded : Ts... { using Ts::operator()...; };   // C++17 idiom
template <class... Ts> Overloaded(Ts...) -> Overloaded<Ts...>;  // deduction
                                             // guide (the boilerplate Go
                                             // saves you with .(type))
template <class T> const char* typeName() {  // Go's %T for the default arm
    if constexpr (std::is_same_v<T, bool>) return "bool";
    else if constexpr (std::is_same_v<T, int>) return "int";
    else return "string";
}

int main() {
    // ---- value switch: character-for-character Go's, minus break ----
    int i = 2;
    std::cout << "Write " << i << " as ";
    switch (i) {
        case 1: std::cout << "one\n"; break;     // break: MANDATORY. Fall
        case 2: std::cout << "two\n"; break;     //   off it and 2 prints
        case 3: std::cout << "three\n"; break;   //   "twothree" — Go's
    }                                            //   auto-break is here.
    // (Want the fall-through? Write [[fallthrough]]; — C++17 made the
    //  INTENTIONAL case explicit, which is the whole Go lesson: silence
    //  = mistake, comment/attribute = deliberate.)

    // ---- multi-value case: Go's `case time.Saturday, time.Sunday:` ----
    // C++'s spelling is stacked labels (same code, shared body — Go
    // just let you write them on one line):
    std::time_t now = std::time(nullptr);
    std::tm tm{};
    localtime_r(&now, &tm);                      // localtime (Go: time.Now())
                                                 //  — _r = thread-safe form
    switch (tm.tm_wday) {                        // 0=Sunday both languages
        case 0:                                  // Sunday — stacked…
        case 6: std::cout << "It's the weekend" << std::endl; break;
        default: std::cout << "It's a weekday" << std::endl;   // Go's default
    }                                            //  == C++'s default

    // ---- tagless switch: `switch { case cond: … }` — NOT portable ----
    // C++ case labels must be CONSTANT expressions (the compiler builds
    // a jump table), so `switch (t.tm_hour < 12) { case true: … }` does
    // not compile (true is constant but the condition isn't a label).
    // The honest port is the if/else chain Go's tagless switch sugar-
    // coats — which is also what C++ reviewers will tell you to write:
    if (tm.tm_hour < 12) std::cout << "It's before noon" << std::endl;
    else                 std::cout << "It's after noon" << std::endl;

    // ---- the type switch: Go's `whatAmI := func(i any)` on 3 values ----
    // Go's `any` = interface{}; C++'s closed-set equivalent is variant.
    // Open sets (any type at runtime) DON'T EXIST in C++ without RTTI +
    // dynamic_cast gymnastics — the any/variant split is a real design
    // decision Go's type switch never asks you to make.
    auto whatAmI = [](std::variant<bool, int, std::string> v) {
        std::visit(Overloaded{
            [](bool)         { std::cout << "I'm a bool" << std::endl; },
            [](int)          { std::cout << "I'm an int" << std::endl; },
            [](const std::string& s) {
                std::cout << "Don't know type " << typeName<std::string>()
                          << std::endl;          // Go: Don't know type string
                (void)s;
            }},
            v);
    };
    whatAmI(true);                               // I'm a bool
    whatAmI(1);                                  // I'm an int
    whatAmI(std::string("hey"));                 // Don't know type string
    // `switch t := i.(type)` binds t per case with the CASE's type;
    // std::visit binds per ALTERNATIVE — same shape, and the compiler
    // checks EXHAUSTIVENESS (miss a variant type = compile error,
    // unlike Go's default-everything .(type))…

    // …but only for the CLOSED set. Go's type switch works on ANY
    // interface value (open set, runtime); C++'s visit needs the list
    // written down (std::any exists but needs a hard-coded cast list —
    // which is exactly what type switch avoids). The two languages
    // made opposite bets about who checks your type analysis:
    // Go: runtime, always right. C++: compile time, but only of what
    // it was TOLD.
}
