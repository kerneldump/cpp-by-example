// `std::getenv` is part of the ISO C/C++ standard library (`<cstdlib>`), while
// mutating environment variables (`setenv`, `unsetenv`) and iterating the
// process table (`environ`) come from POSIX.
#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>

extern "C" char** environ;

// `std::getenv` returns `nullptr` when a variable is unset, allowing a `(value,
// ok)` wrapper analogous to `os.LookupEnv`.
std::pair<std::string, bool> lookupEnv(const std::string& key) {
    if (const char* v = std::getenv(key.c_str())) return {v, true};
    return {"", false};
}

int main() {
    std::cout << "Setting KEY1=value1" << std::endl;
    ::setenv("KEY1", "value1", 1);
    std::cout << "KEY1 = " << std::getenv("KEY1") << std::endl;

    auto [v1, ok1] = lookupEnv("KEY1");
    std::cout << std::boolalpha
              << "KEY1 lookup: " << v1 << ", exists: " << ok1 << std::endl;

    auto [v2, ok2] = lookupEnv("KEY2");
    std::cout << "KEY2 lookup: " << v2 << ", exists: " << ok2 << std::endl;

    ::unsetenv("KEY1");
    std::cout << "after unset, exists: " << lookupEnv("KEY1").second << std::endl;

    // Walk the null-terminated `environ` array (`os.Environ()`).
    int total = 0;
    for (char** e = environ; *e; ++e) {
        if (total < 3) std::cout << "  " << *e << std::endl;
        ++total;
    }
    std::cout << total << " environment variables (first 3 shown)" << std::endl;
}
