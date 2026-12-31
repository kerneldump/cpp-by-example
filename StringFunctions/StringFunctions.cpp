// Where Go provides free functions in the `strings` package, C++ exposes basic
// searches as `std::string` member functions (`find`, `rfind`, `compare`,
// `substr`) and builds higher-level transforms with short loops.
#include <cctype>
#include <iostream>
#include <string>

namespace {
// Alias a generic printing helper, mirroring `var p = fmt.Println`.
auto p = [](const std::string& label, auto&& value) {
    std::cout << label << " " << value << std::endl;
};
}  // namespace

int main() {
    std::cout << std::boolalpha;
    std::string t = "test";

    // `find` returns a byte index or `std::string::npos` when absent, covering
    // `Contains` and `Index`.
    p("Contains:  ", t.find("es") != std::string::npos);

    {
        int count = 0;
        for (size_t i = t.find('t'); i != std::string::npos; i = t.find('t', i + 1))
            ++count;
        p("Count:     ", count);
    }

    // In C++17, `rfind(prefix, 0) == 0` and `compare` check prefixes and
    // suffixes (C++20 adds `starts_with` and `ends_with`).
    p("HasPrefix: ", t.rfind("te", 0) == 0);
    p("HasSuffix: ", t.size() >= 2 && t.compare(t.size() - 2, 2, "st") == 0);
    p("Index:     ", t.find('e'));

    // `Join`, `Repeat`, `Replace`, and `Split` are written directly over
    // `std::string` (`std::string(n, ch)` repeats a single character).
    {
        std::string parts[] = {"a", "b"}, joined;
        for (size_t i = 0; i < 2; ++i) joined += (i ? "-" : "") + parts[i];
        p("Join:      ", joined);
    }

    p("Repeat:     ", std::string(5, 'a'));

    auto replaceN = [](const std::string& s, char fromCh, char toCh, int maxN) {
        std::string o;
        size_t from = 0;
        size_t rem = maxN < 0 ? std::string::npos : static_cast<size_t>(maxN);
        for (size_t pos; rem && (pos = s.find(fromCh, from)) != std::string::npos;
             from = pos + 1, --rem) {
            o.append(s, from, pos - from);
            o += toCh;
        }
        o.append(s, from, std::string::npos);
        return o;
    };
    p("Replace:   ", replaceN("foo", 'o', '0', -1));
    p("Replace:   ", replaceN("foo", 'o', '0', 1));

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

    // `std::tolower` and `std::toupper` fold ASCII bytes (cast to
    // `unsigned char` first); full Unicode case folding requires a library
    // such as ICU.
    {
        std::string up = "test", low = "TEST";
        for (char& c : up)
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        for (char& c : low)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        p("ToLower:   ", low);
        p("ToUpper:   ", up);
    }
}
