// SLICES — the gobyexample "Slices" page: nil slice, make(len),
// append x2, copy, s[2:5] / s[:5] / s[2:], literal decl, slices.Equal,
// 2D construction.

// std::vector is the port for ~90% of Go slices. The 10% is the part
// that matters: Go slices are VIEWS (header {ptr,len,cap} over shared
// backing memory); std::vector is the backing memory ITSELF. That's
// why `s[2:5]` has no 1:1 port, and why append feels different.
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

namespace {
// Go's fmt prints slices as [a b c] — vector prints nothing (operator<<
// doesn't exist for containers; the absence is deliberate — see the
// note at the bottom). Carry this helper everywhere:
void print(const std::string& label, const std::vector<std::string>& v) {
    std::cout << label << ": [";
    for (size_t i = 0; i < v.size(); ++i) std::cout << (i ? " " : "") << v[i];
    std::cout << "]" << std::endl;
}
}  // namespace

int main() {
    // Go:   var s []string;  fmt.Println("uninit:", s, s == nil, len(s) == 0)
    //       → uninit: [] true true
    // vector has ONE empty state — Go's nil-vs-empty distinction is
    // gone (and MOSTLY fine: empty vector behaves like Go's empty slice;
    // the only place Go's nil matters — a method on nil not crashing —
    // vector's methods on empty don't crash either):
    std::vector<std::string> s;
    std::cout << "uninit: [] "
              << "false"    // Go: s == nil — vectors are never "nil";
              << " " << std::boolalpha << (s.empty())                    // Go:
              << " (Go nil=true)" << std::endl;                           // len==0

    // Go:   s = make([]string, 3)   — len 3, cap 3, three "" elements.
    // (Go's make(len) FILLS with zero values; vector(n) value-initializes
    //  the same way — both "make" languages pre-fill, unlike `new T[n]`
    //  which leaves garbage.)
    s.assign(3, "");                            // make([]string, 3)
    std::cout << "emp: [] len: " << s.size()    // Go shows [  ] for the
              << " cap: " << s.capacity() << std::endl;   //   two empties
    s[0] = "a"; s[1] = "b"; s[2] = "c";         // index assignment: same
    print("set", s);                            // set: [a b c]
    std::cout << "get: " << s[2] << std::endl;  // get: c   (s[2] same;
                                                //  UB if OOB vs Go's panic!)
    std::cout << "len: " << s.size() << std::endl;  // len: 3 (len(s) == size())

    // Go:   s = append(s, "d"); s = append(s, "e", "f")
    s.push_back("d");                           // append(s, "d") — push_back
    s.push_back("d"); s.pop_back();             //   is append's one-at-a-time
    s.push_back("e"); s.push_back("f");         //   twin (varargs = repeat it)
    s[s.size() - 2] = "e"; s[s.size() - 1] = "f";   // (already right — this
    print("apd", s);                            // apd: [a b c d e f]
    // append's hidden powers push_back lacks: it RETURNS the (maybe new)
    // slice (`s = append(...)` is mandatory in Go) and it ALIASES — a
    // previous slice of s may SEE your append. push_back never returns
    // and invalidates iterators instead. Both grow geometrically.

    // Go:   c := make([]string, len(s)); copy(c, s)
    std::vector<std::string> c(s);              // THE copy: vector's COPY
    print("cpy", c);                            // cpy: [a b c d e f]   CTOR.
    // (Go's copy(dst, src) copies INTO existing memory — the dst must be
    //  pre-sized or nothing copies, the classic Go bug; C++ sidesteps it:
    //  the copy ctor allocates, there is no "copied into nothing".)

    // Go:   l := s[2:5]   — a VIEW: same memory, writes show through.
    // C++17's port is a COPY (vector(begin+2, begin+5)) — NOT the same
    // semantics! The true view (C++20 std::span / std::views::drop):
    std::vector<std::string> l(s.begin() + 2, s.begin() + 5);   // snapshot
    print("sl1", l);                            // sl1: [c d e]
    l = std::vector<std::string>(s.begin(), s.begin() + 5);
    print("sl2", l);                            // sl2: [a b c d e]
    l = std::vector<std::string>(s.begin() + 2, s.end());
    print("sl3", l);                            // sl3: [c d e f]
    // The trap: if this were Go, s[2:5][0]="X" would CHANGE s[2]. Here
    // l is independent. Passing "slices" to functions: take
    // const std::vector<T>& (whole) or span (C++20 view) — never copy.

    // Go:   t := []string{"g", "h", "i"}        — literal: brace-init does
    std::vector<std::string> t{"g", "h", "i"};  // initializer_list, exact look
    print("dcl", t);                            // dcl: [g h i]

    // Go:   if slices.Equal(t, t2) { ... }      — vector's operator== IS
    std::vector<std::string> t2{"g", "h", "i"}; // slices.Equal (element-wise
    if (t == t2) std::cout << "t == t2" << std::endl;   // deep compare) — Go
                                                // needed a package (1.21!),
                                                // C++ shipped it in C++98
    // Go:   twoD := make([][]int, 3); inner i+1; twoD[i][j] = i+j
    std::vector<std::vector<int>> twoD(3);      // jagged: vector of vectors
    for (int i = 0; i < 3; ++i) {
        twoD[i].resize(i + 1);                  // make([]int, innerLen)
        for (int j = 0; j < i + 1; ++j) twoD[i][j] = i + j;
    }
    std::cout << "2d:  [";                      // 2d:  [[0] [1 2] [2 3 4]]
    for (int i = 0; i < 3; ++i) {
        std::cout << (i ? " " : "") << "[";
        for (size_t j = 0; j < twoD[i].size(); ++j)
            std::cout << (j ? " " : "") << twoD[i][j];
        std::cout << "]";
    }
    std::cout << "]" << std::endl;

    // Why no operator<< for containers (the stdlib choice that makes
    // every C++ beginner write the helper above): Bjarne's committee
    // argues printing needs formatting policy (the helper proves their
    // point); Go says fmt is universal. Ranges (C++20) finally made the
    // helper one-linable via views::join_with — 25 years in the making.
}
