// STRING FUNCTIONS — the gobyexample "String Functions" page: the
// strings package tour (Contains/Count/HasPrefix/HasSuffix/Index/Join/
// Repeat/Replace/Split/ToLower/ToUpper), with the `var p = fmt.Println`
// alias trick.

// All <string> — the C++ answer is "methods, not package functions"
// (Go's strings package exists because Go can't add methods to string;
// C++ made them members from day one). Each port gets one line below.
#include <cctype>
#include <iostream>
#include <string>

namespace {
// Go:   var p = fmt.Println     — aliasing a function to a shorter name.
// C++: same idea, one degree more explicit (variable holding a lambda):
auto p = [](const std::string& label, auto&& value) {   // generic lambda
    std::cout << label << " " << value << std::endl;    // = Println's
};                                                      // multi-arg spacing
}  // namespace

int main() {
    std::cout << std::boolalpha;                  // print true/false like Go
    // Go:   s.Contains("test", "es")           → true
    std::string t = "test";
    p("Contains:  ", t.find("es") != std::string::npos);
    // find returns the index or string::npos (sentinel, not (-1, false))
    // — the Go-port idiom `x.find(y) != npos` everywhere in C++ codebases.

    // Go:   s.Count("test", "t")               → 2
    {
        int count = 0;
        for (size_t i = t.find('t'); i != std::string::npos; i = t.find('t', i + 1))
            ++count;                             // the find-from-pos loop
        p("Count:     ", count);                 // (no Count member; this
    }                                            //  loop is everyone's port)

    p("HasPrefix: ", t.rfind("te", 0) == 0);     // HasPrefix: rfind AT 0
    p("HasSuffix: ", t.size() >= 2 && t.compare(t.size() - 2, 2, "st") == 0);
                                                 // HasSuffix: compare tail
    // (C++20 adds starts_with/ends_with — this topic is their ad too;
    //  if your target is C++20 the two lines above are the whole story.)

    p("Index:     ", t.find('e'));               // Index: find, returning
                                                 // npos-not-(-1,ok)

    // Go:   s.Join([]string{"a","b"}, "-")      → a-b   (no Join member:)
    {
        std::string parts[] = {"a", "b"}, joined;
        for (size_t i = 0; i < 2; ++i) joined += (i ? "-" : "") + parts[i];
        p("Join:      ", joined);
    }

    p("Repeat:     ", std::string(5, 'a'));      // Repeat: string(n, c) —
                                                 // char-only; any string
                                                 // needs the append loop

    // Go:   s.Replace("foo", "o", "0", -1)      → f00   (-1 = all)
    //       s.Replace("foo", "o", "0", 1)       → f0o   (1 = first only)
    // no member — the replace loop, parameterized by n (n < 0 → replace
    // all, matching Go's n argument 1:1):
    auto replaceN = [](const std::string& s, char fromCh, char toCh, int maxN) {
        std::string o;
        size_t from = 0;
        size_t rem = maxN < 0 ? std::string::npos : static_cast<size_t>(maxN);
        for (size_t pos; rem && (pos = s.find(fromCh, from)) != std::string::npos;
             from = pos + 1, --rem) {
            o.append(s, from, pos - from);         // text before the hit
            o += toCh;                             // the replacement
        }
        o.append(s, from, std::string::npos);      // trailing text
        return o;
    };
    p("Replace:   ", replaceN("foo", 'o', '0', -1));  // f00
    p("Replace:   ", replaceN("foo", 'o', '0', 1));   // f0o
    // (boost::algorithm::replace_all is the production port of the -1 case)

    // Go:   s.Split("a-b-c-d-e", "-")            → [a b c d e]
    {
        std::string s = "a-b-c-d-e";
        std::string token;
        std::cout << "Split:      [";
        size_t from = 0;
        bool first = true;
        for (;;) {
            size_t pos = s.find('-', from);
            token = s.substr(from, pos == std::string::npos ? pos : pos - from);
            std::cout << (first ? "" : " ") << token;
            first = false;
            if (pos == std::string::npos) break;
            from = pos + 1;
        }
        std::cout << "]" << std::endl;
    }
    // (std::stringstream + getline(delimiter) is the other way; C++20
    //  views::split is the modern one; no stdlib Split — same verdict
    //  as most of this page: MEMBERS for lookups, LOOPS for transforms)

    // Go:   s.ToLower("TEST") / s.ToUpper("test")
    {
        std::string up = "test", low = "TEST";
        for (char& c : up)
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        for (char& c : low)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        p("ToLower:   ", low);                    // test
        p("ToUpper:   ", up);                     // TEST
        // THE CAVEAT strings.ToLower never earns: this is ASCII/locale
        // case, not UNICODE case. "ß".upper() == "SS" in Go; toupper
        // returns it unchanged. Same trap as strings-and-runes: anything
        // beyond ASCII is a library decision (ICU) in C++, stdlib in Go.
    }

    // Structural difference, one paragraph: Go's strings package takes
    // strings as ARGUMENTS (functions) because methods on built-in
    // types are impossible in Go; C++ put them as MEMBERS because
    // classes are native. Consequence you feel while porting: the
    // function-style calls here (find, compare) chain naturally as
    // methods, and "does it exist?" becomes "which member?" — the
    // std::string member list (find/rfind/compare/substr/…) is your
    // strings package cheat sheet; everything ABOVE the find/substr/
    // loop trio is the part C++ never shipped.
}
