// Go's `fmt.Printf` inherits most of its formatting verbs from C's `<cstdio>`
// `printf` family. Numeric, string, pointer, and width specifiers carry over
// directly, while reflection-based verbs require explicit helpers in C++17
// (C++20 also adds type-safe `std::format`).
#include <bitset>
#include <cstdio>
#include <iostream>
#include <string>

struct Point { int x, y; };

// Helpers for Go's `%q` (escaped quoted string) and `%x` on byte strings.
std::string quote(const std::string& s) {
    std::string o = "\"";
    for (char c : s) { o += (c == '"' || c == '\\') ? "\\" : ""; o += c; }
    return o + "\"";
}
std::string hexString(const std::string& s) {
    char buf[4];
    std::string o;
    for (unsigned char c : s) { std::snprintf(buf, sizeof buf, "%02x", c); o += buf; }
    return o;
}

int main() {
    Point p{1, 2};

    // Go's `%v`, `%+v`, `%#v`, and `%T` rely on runtime reflection; in C++,
    // format struct fields explicitly and use `std::boolalpha` for booleans.
    std::printf("struct1: {%d %d}\n", p.x, p.y);
    std::printf("struct2: {x:%d y:%d}\n", p.x, p.y);
    std::printf("struct3: Point{x:%d, y:%d}\n", p.x, p.y);
    std::printf("type: %s\n", "Point");
    std::cout << "bool: " << std::boolalpha << true << std::endl;

    // Standard `printf` verbs cover integers, characters, hex, floats, strings,
    // and pointers (`std::bitset` formats binary since C++17 `printf` lacks `%b`).
    std::printf("int: %d\n", 123);
    std::printf("bin: %s\n", std::bitset<4>(14).to_string().c_str());
    std::printf("char: %c\n", 33);
    std::printf("hex: %x\n", 456);
    std::printf("float1: %f\n", 78.9);
    std::printf("float2: %e\n", 123400000.0);
    std::printf("float3: %E\n", 123400000.0);
    std::printf("str1: %s\n", "\"string\"");
    std::cout << "str2: " << quote("\"string\"") << std::endl;
    std::cout << "str3: " << hexString("hex this") << std::endl;
    std::printf("pointer: %p\n", static_cast<void*>(&p));

    // Width, precision, and `-` left-alignment flags match Go's `fmt` syntax.
    std::printf("width1: |%6d|%6d|\n", 12, 345);
    std::printf("width2: |%6.2f|%6.2f|\n", 1.2, 3.45);
    std::printf("width3: |%-6.2f|%-6.2f|\n", 1.2, 3.45);
    std::printf("width4: |%6s|%6s|\n", "foo", "b");
    std::printf("width5: |%-6s|%-6s|\n", "foo", "b");

    // `snprintf` formats into a bounded buffer (`fmt.Sprintf`), and `fprintf`
    // writes to an arbitrary `FILE*` stream (`fmt.Fprintf`).
    char buf[64];
    std::snprintf(buf, sizeof buf, "sprintf: a %s", "string");
    std::cout << buf << std::endl;
    std::fprintf(stderr, "io: an %s\n", "error");
}
