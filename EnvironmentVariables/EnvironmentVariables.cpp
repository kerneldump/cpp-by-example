// This example reads and writes ENVIRONMENT VARIABLES — the gobyexample
// "Environment Variables" page (os.Setenv/Getenv/LookupEnv/Environ).

// Precision on the "stdlib vs POSIX" line, because it matters for
// portability claims: std::getenv IS ISO standard — <cstdlib> has had
// it since C89/C++98. What's POSIX-only is the WRITE side (setenv,
// unsetenv) and the full-table global `environ`. So reads are
// guaranteed anywhere C++ compiles; writes are Unix-side (Windows has
// _putenv — a detail Go's os.Setenv hides, and we're showing you the
// layer it hides).
#include <cstdlib>   // std::getenv: standard. setenv: POSIX.
#include <iostream>
#include <string>
#include <utility>

// `environ` is the POSIX array of "KEY=VALUE" strings, NULL-terminated.
// The system headers declare it like this — extern "C" because it IS a
// C global; match the declaration you're shadowing.
extern "C" char** environ;

// Go:   value, ok := os.LookupEnv("KEY1")
// Go returns (string, bool) — getenv returns char* or NULL, which is
// the same information in C's only "optional" type. The bool comes
// free if you remember: NULL can mean "unset", but NOT "set to empty"
// (POSIX lets you setenv("K","") legitimately — then both are ""!).
std::pair<std::string, bool> lookupEnv(const std::string& key) {
    if (const char* v = std::getenv(key.c_str())) return {v, true};
    return {"", false};
}

int main() {
    // Go:   os.Setenv("KEY1", "value1")
    std::cout << "Setting KEY1=value1" << std::endl;
    ::setenv("KEY1", "value1", 1);        // 1 = overwrite if present

    // Go:   os.Getenv("KEY1")  — "" whether set-to-empty or unset (same
    // Go wart as the NULL-vs-empty distinction above!)
    std::cout << "KEY1 = " << std::getenv("KEY1") << std::endl;

    // Go:   value, ok := os.LookupEnv("KEY1")
    auto [v1, ok1] = lookupEnv("KEY1");
    std::cout << std::boolalpha
              << "KEY1 lookup: " << v1 << ", exists: " << ok1 << std::endl;

    // Go:   value, ok := os.LookupEnv("KEY2")  — unset
    auto [v2, ok2] = lookupEnv("KEY2");
    std::cout << "KEY2 lookup: " << v2 << ", exists: " << ok2 << std::endl;

    // Go:   os.Unsetenv("KEY1")
    ::unsetenv("KEY1");
    std::cout << "after unset, exists: " << lookupEnv("KEY1").second << std::endl;

    // Go:   env := os.Environ(); fmt.Println(len(env)); env[0..2]
    int total = 0;
    for (char** e = environ; *e; ++e) {
        if (total < 3) std::cout << "  " << *e << std::endl;   // first 3, like Go
        ++total;
    }
    std::cout << total << " environment variables (first 3 shown)" << std::endl;

    // Portability note: setenv/unsetenv are POSIX, not MSVC (which has
    // _putenv_s instead) — the usual story when "works on macOS+Linux"
    // meets the stdlib's Windows blind spots. On our targets, all good.
}
