// This example shows DEFER-style cleanup — the gobyexample "Defer"
// page (createFile + deferred closeFile).

// C++ has NO defer keyword. The stdlib answer is RAII: resources are
// released by DESTRUCTORS when the scope ends — same guarantee,
// different spelling. For arbitrary deferred code, the community idiom
// is a "scope guard": an object whose destructor runs the lambda you
// gave it. That's `defer` rebuilt in 6 lines. ISO C++ still has no
// std::finally — the Library Fundamentals TS sketched std::scope_exit
// but it never became the standard; the shipped versions are library
// ones: gsl::finally, Folly's SCOPE_EXIT, Boost.ScopeExit.
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <string>

// The scope guard. Go:   defer closeFile(f)
// C++:   ScopeGuard closeGuard{[&]{ closeFile(f); }};
// Runs at scope exit on BOTH normal return and exceptions — defer has
// the same guarantee (deferred calls run during panic unwinding too).
class ScopeGuard {
public:
    explicit ScopeGuard(std::function<void()> onExit) : onExit_(std::move(onExit)) {}
    ~ScopeGuard() { onExit_(); }                    // the "defer" happens here
    ScopeGuard(const ScopeGuard&) = delete;         // one owner, like any
    ScopeGuard& operator=(const ScopeGuard&) = delete;  // resource wrapper
private:
    std::function<void()> onExit_;
};

std::string tmpPath(const std::string& name) {
    // Go:   filepath.Join(os.TempDir(), "defer.txt")
    // (std::filesystem::temp_directory_path needs <filesystem> — see
    // the Directories topic for the full tour.)
    return "/tmp/" + name;
}

std::ofstream createFile(const std::string& path) {
    std::cout << "create file" << std::endl;
    std::ofstream f(path);
    return f;  // NRVO/move: ofstream is moveable — Go's *os.File pointer
               // and C++'s moved handle both "hand the handle over"
}

int main() {
    std::string path = tmpPath("defer.txt");
    // Declared first, so this guard runs last — removing the file after `closeGuard`.
    ScopeGuard unlinkGuard{[&path] { std::remove(path.c_str()); }};

    std::ofstream f = createFile(path);

    // Go:   defer closeFile(f)         — written RIGHT AFTER createFile
    // C++:  ScopeGuard closeGuard{...} — same position, same semantics:
    // you pair the cleanup with the acquisition, far from the exit.
    ScopeGuard closeGuard{[&f] {
        std::cout << "closing file" << std::endl;   // closeFile's fmt.Println
        f.close();                                  // then the real Close()
    }};

    f << "hello," << std::endl;                     // Go: f.WriteString("hello,")

    // GO'S OTHER DEFER LESSON: multiple defers run LIFO —
    // defer A(); defer B()  prints B then A. ScopeGuards in one scope
    // destroy in REVERSE declaration order — identical LIFO:
    ScopeGuard guardA{[] {
        std::cout << "guardA (declared 1st, runs 2nd)" << std::endl;
    }};
    ScopeGuard guardB{[] {
        std::cout << "guardB (declared 2nd, runs 1st)" << std::endl;
    }};

    // Unwinding at the closing }: guardB, guardA, closeGuard (each
    // guard destructs in reverse of its declaration — so closeGuard,
    // declared before this pair, runs DEAD LAST: acquisition order
    // reversed for release, exactly like Go's defer stack).
    // Where defer beats plain RAII: one-off cleanup code with no object
    // to own. Where RAII beats defer: you can't FORGET to "defer the
    // close" — the destructor is the type, not a line of code.
}
