// NUMBER PARSING — string → int/float conversions — the gobyexample
// "Number Parsing" page (strconv.ParseFloat/ParseInt/ParseUint/Atoi).

// std::stoi/stol/stod & friends (<string>, stdlib) do the job; the
// differences from strconv are in the ERROR channel: strconv returns
// (value, err), std::sto* THROWS (invalid_argument/out_of_range), and
// std::from_chars (<charconv>, C++17) returns an error CODE struct —
// three philosophies, same 10 lines of code.
#include <charconv>     // std::from_chars — the no-exception path
#include <cstdlib>      // std::strtod etc. (what stoi used to be)
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>  // the single-buffer home for from_chars' input

int main() {
    // Go:   f, _ := strconv.ParseFloat("1.234", 64)
    double f = std::stod("1.234");               // "parse to double"
    std::cout << f << std::endl;                 // 1.234

    // Go:   i, _ := strconv.ParseInt("123", 0, 64)
    // ParseInt's base-0 = auto-detect (decimal here):
    long long i = std::stoll("123", nullptr, 10);   // stoll = string→long long
    std::cout << i << std::endl;                    // 123
    // (nullptr = "no endptr needed" — the err-slot Go fills with nil.)

    // Go:   d, _ := strconv.ParseInt("0x1c8", 0, 64)   → 456
    // base 0 in strconv means "figure it out" — stoll's base 0 does the
    // SAME (0x prefix → hex):
    long long d = std::stoll("0x1c8", nullptr, 0);
    std::cout << d << std::endl;                 // 456

    // Go:   u, _ := strconv.ParseUint("789", 0, 64)
    unsigned long long u = std::stoull("789", nullptr, 10);
    std::cout << u << std::endl;                 // 789

    // Go:   k, _ := strconv.Atoi("135")            ("A to I" = string→int)
    int k = std::stoi("135");                     // stoi IS the Atoi port
    std::cout << k << std::endl;                  // 135

    // Go:   _, e := strconv.Atoi("wat")            → err printed
    // The interesting case — strconv's (value, err) vs the throw:
    try {
        int bad = std::stoi("wat");               // no digits at all...
        (void)bad;
    } catch (const std::invalid_argument& e) {    // "no conversion" —
        std::cout << "parsing \"wat\": invalid syntax" << std::endl;
        // (Go: strconv.NumError{Func:"Atoi", Num:"wat", Err:ErrSyntax}.
        //  C++'s e.what() is just "stoi" — the error PAYLOAD is thinner;
        //  which position failed is what from_chars tells you.)
    }
    // out_of_range is the other catch: "9999999999999999999999" →
    // Go's ErrRange, C++'s std::out_of_range. Same two failure kinds.

    // The MODERN stdlib answer — from_chars: no exceptions, no locale,
    // returns {ptr, ec}; the fastest option and the closest to
    // strconv's (value, err) SHAPE:
    int num = 0;
    // Bind the literal to ONE object first: from_chars reads [first,
    // last), and ptr - input is UB if the two "42x" literals turn out
    // to be distinct arrays ([lex.string] leaves pooling unspecified);
    // clang also refuses literal + 3 outright (-Wstring-plus-int).
    std::string_view input = "42x";
    auto [ptr, ec] = std::from_chars(input.data(), input.data() + input.size(),
                                     num);                      // stops at 'x'
    if (ec == std::errc()) {                                    // errc{} == "no error"
        std::cout << "from_chars: " << num << std::endl;        // 42
        std::cout << "stopped at offset " << (ptr - input.data()) << std::endl;  // 2
    }
    // from_chars caveat (2024-era compilers): integers are universal;
    // FLOAT support arrived later (gcc 11+; older Apple clang lacks it)
    // — hence stod is still the portable float path. Check your
    // __cpp_lib_from_chars feature-test macro before relying on it.

    // The trailing-garbage subtlety both languages share: ParseInt and
    // stoi both ACCEPT "12abc"→12 (stop at first invalid char —
    // actually no: stoi THROWS on "12abc"? No — stoi parses the prefix,
    // "12abc" → 12, endptr tells you where it stopped. Go's ParseInt
    // REJECTS "12abc" outright. That's a real semantic difference:
    // strconv is strict, std::sto* is prefix-greedy like scanf. If you
    // need "whole string or error" — from_chars + check ptr == last.)
}
