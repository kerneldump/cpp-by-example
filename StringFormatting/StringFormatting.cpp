// STRING FORMATTING — the gobyexample "String Formatting" page: every
// fmt verb (%v %+v %#v %T %t %d %b %c %x %f %e %E %s %q %p + width
// variants + Sprintf + Fprintf(os.Stderr,...)).

// The C++ answer is the one Go copied: C's printf (<cstdio>) — same
// verbs, same widths, because Go's fmt package was explicitly designed
// "like printf". Verbs printf shares: %d %b? no %b %c %x %f %e %E %s %p
// + ALL the width/precision syntax (|%6d| etc. are IDENTICAL). Verbs
// printf lacks are the REFLECTION verbs (%v %+v %#v %T %t %q) — they
// need type introspection printf threw away; ports below, with their
// costs annotated. Sprintf→snprintf, Fprintf(os.Stderr)→fprintf(stderr).
#include <bitset>
#include <cstdio>
#include <iostream>
#include <string>

struct Point { int x, y; };      // Go: type point struct { x, y int }

// fmt's %q (quote + escape) — hand-rolled, 5 lines, needed twice:
std::string quote(const std::string& s) {
    std::string o = "\"";
    for (char c : s) { o += (c == '"' || c == '\\') ? "\\" : ""; o += c; }
    return o + "\"";
}
std::string hexString(const std::string& s) {          // %x on a string
    char buf[4];
    std::string o;
    for (unsigned char c : s) { std::snprintf(buf, sizeof buf, "%02x", c); o += buf; }
    return o;
}

int main() {
    Point p{1, 2};

    // ---- the reflection verbs printf CAN'T do ----
    // Go: fmt.Printf("struct1: %v\n", p)  → {1 2}
    std::printf("struct1: {%d %d}\n", p.x, p.y);       // no %v: NAME the
    // Go: fmt.Printf("struct2: %+v\n", p) → {x:1 y:2}  fields. C++ has no
    std::printf("struct2: {x:%d y:%d}\n", p.x, p.y);   // reflection (C++26
    // Go: fmt.Printf("struct3: %#v\n", p) → main.point{x:1, y:2}
    std::printf("struct3: Point{x:%d, y:%d}\n", p.x, p.y);
    // Go: fmt.Printf("type: %T\n", p)     → main.point
    std::printf("type: %s\n", "Point");                // no %T either —
    // Go: fmt.Printf("bool: %t\n", true)  → true      // typeid().name() is
    std::cout << "bool: " << std::boolalpha << true << std::endl;  // mangled;
                                                   // demangling is a libc
                                                   // extension (abi::__cxa_
                                                   // demangle). Lesson: the
                                                   // verbs Go added on TOP
                                                   // of printf are exactly
                                                   // the ones C++ lacks.

    // ---- the verbs printf HAS (identical to Go) ----
    std::printf("int: %d\n", 123);                 // 123
    std::printf("bin: %s\n", std::bitset<4>(14).to_string().c_str());  // 1110
    // (no %b — bitset to_string is the port; Go's %b prints minimal-width,
    //  bitset fixed-width: bitset<8>(14) = "00001110" — trim if it matters)
    std::printf("char: %c\n", 33);                 // !  — %c is the SAME
    std::printf("hex: %x\n", 456);                 // 1c8 — %x is the SAME
    std::printf("float1: %f\n", 78.9);             // 78.900000 — Go's %f IS
    std::printf("float2: %e\n", 123400000.0);      // 1.234000e+08  printf's
    std::printf("float3: %E\n", 123400000.0);      // 1.234000E+08  verbatim
    std::printf("str1: %s\n", "\"string\"");       // "string"
    std::cout << "str2: " << quote("\"string\"") << std::endl;   // %q: "\"string\""
    std::cout << "str3: " << hexString("hex this") << std::endl; // %x on string
    std::printf("pointer: %p\n", static_cast<void*>(&p));  // 0x7ff... (%p same)

    // ---- width/precision: BYTE-FOR-BYTE identical (the giveaway that
    //      Go's fmt is printf in Go clothing) ----
    std::printf("width1: |%6d|%6d|\n", 12, 345);         // |    12|   345|
    std::printf("width2: |%6.2f|%6.2f|\n", 1.2, 3.45);   // |  1.20|  3.45|
    std::printf("width3: |%-6.2f|%-6.2f|\n", 1.2, 3.45); // |-left: the '-' flag
    std::printf("width4: |%6s|%6s|\n", "foo", "b");      // |   foo|     b|
    std::printf("width5: |%-6s|%-6s|\n", "foo", "b");    // |foo   |b     |

    // ---- Sprintf / Fprintf ----
    char buf[64];
    std::snprintf(buf, sizeof buf, "sprintf: a %s", "string");  // Sprintf's
    std::cout << buf << std::endl;                    // buffer+size = the
                                                      // safety Go removed
    std::fprintf(stderr, "io: an %s\n", "error");     // Fprintf(os.Stderr,…)
    // (stderr: same FILE* in both; redirected by `2>&1` identically)

    // The 2021-era way, if you can require C++20: std::format (<format>;
    // gcc 13+/clang 14+) — {} placeholders, type-SAFE (compile-time
    // checked format string!), and it is LITERALLY the same syntax Go
    // rejected... wait, no: Go's %v vs format's {} — format ships the
    // type safety that neither printf (UB on mismatch!) nor fmt (runtime
    // %!d(string=hi) noise) can give you. This topic's takeaway: if a
    // verb looks like printf's it IS printf's; if it looks like magic
    // (v/T/q) it's Go's reflection — and C++ has no magic, yet (std::format
    // refuses to reflect: {} calls operator<< or a formatter you write —
    // the same "write it yourself" verdict as %v for a struct).
}
