// C++ provides regular expressions in `<regex>`. Note two differences from
// Go's `regexp`: `std::regex_search` performs unanchored substring searches
// like Go's `MatchString`/`FindString` (`std::regex_match` requires a full
// match), and `std::regex` uses a backtracking engine rather than linear-time
// RE2 (use Google's `re2` library for untrusted patterns).
#include <cctype>
#include <iostream>
#include <regex>
#include <string>
#include <vector>

namespace {
void printStrs(const std::vector<std::string>& v) {
    std::cout << "[";
    for (size_t i = 0; i < v.size(); ++i) std::cout << (i ? " " : "") << v[i];
    std::cout << "]" << std::endl;
}
void printIdx(const std::vector<int>& v) {
    std::cout << "[";
    for (size_t i = 0; i < v.size(); ++i) std::cout << (i ? " " : "") << v[i];
    std::cout << "]" << std::endl;
}
std::string toUpper(const std::string& s) {
    std::string o;
    for (unsigned char c : s) o += static_cast<char>(std::toupper(c));
    return o;
}
}  // namespace

int main() {
    const std::string pat = "p([a-z]+)ch";

    // Test a pattern directly, or compile a reusable `std::regex` (which throws
    // `std::regex_error` on invalid syntax, similar to `regexp.MustCompile`).
    bool match = std::regex_search(std::string("peach"), std::regex(pat));
    std::cout << std::boolalpha << match << std::endl;

    std::regex r(pat);
    std::cout << std::regex_search(std::string("peach"), r) << std::endl;

    // `std::smatch` captures the leftmost match (`m[0]`), its start/end byte
    // offsets, and any parenthesized submatches (`m[1]`, ...).
    std::string s = "peach punch";
    std::smatch m;
    if (std::regex_search(s, m, r))
        std::cout << m[0].str() << std::endl;

    if (std::regex_search(s, m, r)) {
        std::cout << "idx: ";
        printIdx({static_cast<int>(m.position(0)),
                  static_cast<int>(m.position(0) + m.length(0))});
    }

    if (std::regex_search(s, m, r)) {
        std::vector<std::string> subs;
        for (size_t i = 0; i < m.size(); ++i) subs.push_back(m[i].str());
        printStrs(subs);
    }

    if (std::regex_search(s, m, r)) {
        std::vector<int> idx;
        for (size_t i = 0; i < m.size(); ++i) {
            idx.push_back(m.position(i));
            idx.push_back(m.position(i) + static_cast<int>(m.length(i)));
        }
        printIdx(idx);
    }

    // `std::sregex_iterator` enumerates all non-overlapping matches in a
    // string, covering `FindAllString` and `FindAllStringSubmatchIndex`.
    std::string all = "peach punch pinch";
    std::vector<std::string> found;
    for (auto it = std::sregex_iterator(all.begin(), all.end(), r);
         it != std::sregex_iterator(); ++it)
        found.push_back((*it)[0].str());
    printStrs(found);

    std::cout << "all: [";
    {
        bool first = true;
        for (auto it = std::sregex_iterator(all.begin(), all.end(), r);
             it != std::sregex_iterator(); ++it) {
            const std::smatch& mm = *it;
            std::cout << (first ? "" : " ") << "[";
            for (size_t i = 0; i < mm.size(); ++i) {
                if (i) std::cout << " ";
                std::cout << mm.position(i) << " "
                          << mm.position(i) + static_cast<int>(mm.length(i));
            }
            std::cout << "]";
            first = false;
        }
    }
    std::cout << "]" << std::endl;

    // Stop after `two.size() < 2` to cap results like `FindAllString(all, 2)`.
    {
        std::vector<std::string> two;
        for (auto it = std::sregex_iterator(all.begin(), all.end(), r);
             it != std::sregex_iterator() && two.size() < 2; ++it)
            two.push_back((*it)[0].str());
        printStrs(two);
    }

    std::cout << std::regex_search(std::string("peach"), r) << std::endl;
    std::cout << "regexp: " << pat << std::endl;

    // `std::regex_replace` substitutes replacement strings (`ReplaceAllString`),
    // while dynamic callback replacement (`ReplaceAllFunc`) iterates with
    // `std::sregex_iterator`.
    std::cout << std::regex_replace(std::string("a peach"), r, "<fruit>")
              << std::endl;

    {
        std::string in = "a peach";
        std::string out;
        auto it = std::sregex_iterator(in.begin(), in.end(), r);
        std::string::const_iterator pos = in.cbegin();
        for (; it != std::sregex_iterator(); ++it) {
            out.append(pos, it->position() + in.cbegin());
            out += toUpper((*it)[0].str());
            pos = it->position() + it->length() + in.cbegin();
        }
        out.append(pos, in.cend());
        std::cout << out << std::endl;
    }
}
