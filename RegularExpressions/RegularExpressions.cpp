// REGULAR EXPRESSIONS — the gobyexample "Regular Expressions" page:
// MatchString, Compile, FindString/Index/Submatch, FindAll, MustCompile,
// ReplaceAllString, ReplaceAllFunc(bytes.ToUpper).

// std::regex (<regex>, stdlib) covers ALL of it — the stdlib-has-it
// case. Two deltas that matter: (1) the engine is backtracking, not
// RE2 (see the warning at the bottom); (2) Go's "find" methods are
// C++'s regex_SEARCH (unanchored), while regex_match = Go's anchored
// ^...$ — the search/match split is the #1 port mix-up.
#include <cctype>
#include <iostream>
#include <regex>
#include <string>
#include <vector>

namespace {
void printStrs(const std::vector<std::string>& v) {   // Go's [a b] printing
    std::cout << "[";
    for (size_t i = 0; i < v.size(); ++i) std::cout << (i ? " " : "") << v[i];
    std::cout << "]" << std::endl;
}
void printIdx(const std::vector<int>& v) {            // Go's [0 5]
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
    const std::string pat = "p([a-z]+)ch";            // "p([a-z]+)ch"

    // Go:   match, _ := regexp.MatchString("p([a-z]+)ch", "peach")
    // Go's unexported-but-convenient one-shot: search WITHOUT compiling
    // a reusable regexp. C++ port = regex_search with a temp regex:
    bool match = std::regex_search(std::string("peach"), std::regex(pat));
    std::cout << std::boolalpha << match << std::endl;        // true

    // Go:   r, _ := regexp.Compile(pat)   — the reusable form:
    std::regex r(pat);                               // Compile (the throw IS
                                                     //   the err; see MustCompile)
    // Go:   r.MatchString("peach")
    std::cout << std::regex_search(std::string("peach"), r) << std::endl;  // true

    // Go:   r.FindString("peach punch") — leftmost match, anywhere.
    // regex_search FILLS the smatch as a side effect of returning true:
    std::string s = "peach punch";
    std::smatch m;
    if (std::regex_search(s, m, r))
        std::cout << m[0].str() << std::endl;               // peach

    // Go:   "idx:", r.FindStringIndex("peach punch") → [0 5]
    if (std::regex_search(s, m, r)) {
        std::cout << "idx: ";
        printIdx({static_cast<int>(m.position(0)),
                  static_cast<int>(m.position(0) + m.length(0))});
    }

    // Go:   r.FindStringSubmatch(...) → [peach ea]  (whole + groups;
    // the group is "ea": p + ([a-z]+) + ch must spell "peach")
    if (std::regex_search(s, m, r)) {
        std::vector<std::string> subs;
        for (size_t i = 0; i < m.size(); ++i) subs.push_back(m[i].str());
        printStrs(subs);                                    // [peach ea]
    }

    // Go:   r.FindStringSubmatchIndex(...) → [0 5 1 3]  (offset pairs)
    if (std::regex_search(s, m, r)) {
        std::vector<int> idx;
        for (size_t i = 0; i < m.size(); ++i) {
            idx.push_back(m.position(i));
            idx.push_back(m.position(i) + static_cast<int>(m.length(i)));
        }
        printIdx(idx);                                      // [0 5 1 3]
    }

    // Go:   r.FindAllString("peach punch pinch", -1)  — -1 = all matches.
    // C++'s FindAll is sregex_iterator — the "iterate all matches"
    // idiom (every C++ regex codebase has this exact loop):
    std::string all = "peach punch pinch";
    std::vector<std::string> found;
    for (auto it = std::sregex_iterator(all.begin(), all.end(), r);
         it != std::sregex_iterator(); ++it)
        found.push_back((*it)[0].str());
    printStrs(found);                                       // [peach punch pinch]

    // Go:   "all:", r.FindAllStringSubmatchIndex(all, -1)
    //       → [[0 5 1 3] [6 11 7 9] [12 17 13 15]]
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

    // Go:   r.FindAllString(all, 2)  — n = cap on results:
    {
        std::vector<std::string> two;
        for (auto it = std::sregex_iterator(all.begin(), all.end(), r);
             it != std::sregex_iterator() && two.size() < 2; ++it)
            two.push_back((*it)[0].str());
        printStrs(two);                                     // [peach punch]
    }

    // Go:   r.Match([]byte("peach")) — bytes vs string is ONE type in
    // C++ (std::string_view over bytes): no separate byte overload.
    std::cout << std::regex_search(std::string("peach"), r) << std::endl;  // true

    // Go:   r = regexp.MustCompile(pat)  — Compile that PANICS on a bad
    // pattern. C++'s std::regex ctor already throws regex_error — so
    // std::regex IS MustCompile; the non-throwing Compile has to be
    // hand-rolled (try/catch around the ctor).
    // (std::basic_regex has NO str() — another Boost-ism the standard
    //  left out; keep the pattern text yourself, as Go's Regexp does.)
    std::cout << "regexp: " << pat << std::endl;           // p([a-z]+)ch

    // Go:   r.ReplaceAllString("a peach", "<fruit>")
    std::cout << std::regex_replace(std::string("a peach"), r, "<fruit>")
              << std::endl;                                 // a <fruit>

    // Go:   r.ReplaceAllFunc(in, bytes.ToUpper) — replace via callback.
    // std::regex_replace takes a FORMAT STRING ($1 backrefs), not a
    // function — the callback overload is another Boost-ism the standard
    // omitted. ReplaceAllFunc's port is the copy-between-matches loop
    // (every C++ codebase that needs dynamic replacement has this loop):
    {
        std::string in = "a peach";
        std::string out;
        auto it = std::sregex_iterator(in.begin(), in.end(), r);
        auto last = it;                                   // end sentinel ctor
        std::string::const_iterator pos = in.cbegin();
        for (; it != std::sregex_iterator(); ++it) {
            out.append(pos, it->position() + in.cbegin()); // text BEFORE match
            out += toUpper((*it)[0].str());                // replaced by callback
            pos = it->position() + it->length() + in.cbegin();
        }
        out.append(pos, in.cend());                        // trailing text
        std::cout << out << std::endl;                     // a PEACH
    }

    // THE warning Go's RE2 heritage makes loud, std::regex ignores:
    // std::regex is BACKTRACKING — patterns like (a+)+$ on adversarial
    // input blow up EXPONENTIALLY (catastrophic backtracking: seconds,
    // minutes, never). Go's regexp (and RE2, RE2's descendants) are
    // guaranteed LINEAR time by construction — no backtracking exists.
    // Rule of thumb the industry converged on: std::regex for configs
    // and trusted patterns; NEVER for user-supplied patterns at a
    // boundary — that's the RE2/Google-re2 (or HyperScan) conversation,
    // exactly like Go's crypto/tls-never-re-validate story: use the
    // purpose-built safe thing at the boundary.
}
