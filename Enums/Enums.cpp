// This example introduces ENUMS with String() methods — the gobyexample
// "Enums" page (Seasons with iota and a String method).

#include <iostream>
#include <string>

// Go:   type Season int
//       const ( Spring Season = iota; Summer; Fall; Winter )
//       func (s Season) String() string { names := [...]string{...}; return names[s] }
//
// C++ answer: `enum class` (scoped enum). Go's iota auto-numbering is
// just the implicit enumerator values C++ already gives (0,1,2,...).
// `enum class` vs plain enum ≈ the difference between Go's named types
// and plain ints: a plain enum converts to int freely (Go would never
// let a Season be an int by accident); enum class does NOT — you must
// cast, which is exactly what the magic-number checker wants.
enum class Season { Spring, Summer, Fall, Winter };

// Go gives String() "for free" via the fmt.Stringer interface — but
// nothing FORCES you to write it; print a Season without one and Go
// silently prints the int (the "magic value" bug C++ folks hit too).
// C++ equivalent: a toString function. The real safety net is the
// switch below: -Wall -Wextra -Werror makes gcc/clang WARN when a
// switch over an enum class misses a case — Go has no compiler-enforced
// exhaustiveness. That's C++'s counter-offer to Go's interface.
std::string toString(Season s) {
    switch (s) {
        case Season::Spring: return "Spring";
        case Season::Summer: return "Summer";
        case Season::Fall:   return "Fall";
        case Season::Winter: return "Winter";
        // delete a case: -Werror turns the warning into a build failure.
    }
    return "Unknown";  // Go's String() out-of-range would PANIC (index
                       // out of range on names[s]); C++ lands here instead.
}

int main() {
    // The magic-number discipline (gobyexample's point): print Season(10)
    // in Go → panic. Here: out-of-range enum value → "Unknown", no UB
    // from an unchecked array index because the switch is the lookup.
    for (Season s : {Season::Spring, Season::Summer, Season::Fall, Season::Winter})
        std::cout << static_cast<int>(s) << " " << toString(s) << std::endl;
    // 0 Spring / 1 Summer / 2 Fall / 3 Winter — the iota output, exactly.
}
