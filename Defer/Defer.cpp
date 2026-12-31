// C++ has no `defer` keyword; resource cleanup normally lives in RAII
// destructors. For ad-hoc scope-exit actions, a small `ScopeGuard` runs a
// callback when leaving scope (on both normal return and exception unwinding).
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <string>

class ScopeGuard {
public:
    explicit ScopeGuard(std::function<void()> onExit)
        : onExit_(std::move(onExit)) {}
    ~ScopeGuard() { onExit_(); }
    ScopeGuard(const ScopeGuard&) = delete;
    ScopeGuard& operator=(const ScopeGuard&) = delete;
private:
    std::function<void()> onExit_;
};

std::string tmpPath(const std::string& name) {
    return "/tmp/" + name;
}

std::ofstream createFile(const std::string& path) {
    std::cout << "create file" << std::endl;
    return std::ofstream(path);
}

int main() {
    std::string path = tmpPath("defer.txt");
    ScopeGuard unlinkGuard{[&path] { std::remove(path.c_str()); }};

    std::ofstream f = createFile(path);

    // Pair cleanup right next to acquisition, mirroring `defer closeFile(f)`.
    ScopeGuard closeGuard{[&f] {
        std::cout << "closing file" << std::endl;
        f.close();
    }};

    f << "hello," << std::endl;

    // Local objects destroy in reverse declaration order, matching Go's LIFO
    // `defer` stack (`guardB`, then `guardA`, then `closeGuard`, then `unlinkGuard`).
    ScopeGuard guardA{[] {
        std::cout << "guardA (declared 1st, runs 2nd)" << std::endl;
    }};
    ScopeGuard guardB{[] {
        std::cout << "guardB (declared 2nd, runs 1st)" << std::endl;
    }};
}
