// This example walks DIRECTORIES: create temp dirs/files, write, read,
// stat, list, remove — the gobyexample "Directories" page (os.MkdirTemp,
// os.CreateTemp, os.ReadFile...).

// Good news story: most of Go's os.* file helpers landed in the C++
// stdlib in C++17 as <filesystem>. The last mile (real temp files) is
// still POSIX — noted below.
#include <cstdio>          // std::tmpnam's honest alternative is mkdtemp (POSIX)
#include <filesystem>      // the C++17 answer to Go's os + path/filepath
#include <fstream>
#include <iostream>
#include <string>
#include <unistd.h>        // mkdtemp is DECLARED here (POSIX). It compiles
                           // on Linux only because libstdc++ pulls
                           // <unistd.h> in transitively; macOS libc++
                           // fails: "no member named 'mkdtemp'".
                           // Include what you use.

namespace fs = std::filesystem;

int main() {
    // Go:   base, _ := os.MkdirTemp("", "dir")
    // std::filesystem has NO MkdirTemp — temp names are POSIX:
    char tmpl[] = "/tmp/dir-XXXXXX";            // mkdtemp mutates this buffer
    const char* base = ::mkdtemp(tmpl);         // Go's os.MkdirTemp in one
    if (!base) { std::perror("mkdtemp"); return 1; }   //  call — but it
    std::cout << "created temp dir: " << base << std::endl;   // returns NULL on
                                                       //  failure (v1 printed
                                                       //  "(null)" then built
                                                       //  a path from it)

    // Go:   file, _ := os.CreateTemp(base, "file")
    // No stdlib temp-file creator either; deterministic name inside the
    // unique dir is the portable workaround (X is POSIX, like mkdtemp):
    fs::path tempFile = fs::path(base) / "file-1";
    { std::ofstream(tempFile) << "hello"; }     // Go: f.WriteString("hello")
    std::cout << "created temp file: " << tempFile.string() << std::endl;

    // Go:   os.WriteFile(path, []byte("hello world"), 0666)
    { std::ofstream out{fs::path(base) / "test.txt"}; out << "hello world"; }
    // (std::filesystem can CREATE, but "write bytes" is <fstream> —
    // Go's one-liner os.WriteFile is still three lines in stdlib C++.)

    // Go:   data, _ := os.ReadFile(path)  — no std::filesystem::read_file
    // exists (C++23 did not add one); the slurp below is the answer:
    std::ifstream r{fs::path(base) / "test.txt"};
    std::string contents((std::istreambuf_iterator<char>(r)),
                          std::istreambuf_iterator<char>());   // the infamous
    std::cout << "read: " << contents << std::endl;             // slurp idiom

    // Go:   info, _ := os.Stat(path); info.Size() / info.IsDir()
    std::error_code ec;
    auto size = fs::file_size(fs::path(base) / "test.txt", ec);
    // v1 passed ec and then IGNORED it — checking it is the whole point
    // of the overload (Go's `if err != nil`), and the next line called
    // the THROWING is_directory with no ec at all: one error style per
    // statement, pick one and finish the job.
    if (ec) { std::cerr << "stat: " << ec.message() << "\n"; return 1; }
    bool isDir = fs::is_directory(fs::path(base) / "test.txt", ec);
    std::cout << std::boolalpha
              << "size: " << size << " bytes, is dir: " << isDir << std::endl;
    // NOTE the error_code argument: without it, fs throws on missing
    // files; with it, you get Go's (value, err) tuple style.

    // Go:   entries, _ := os.ReadDir(base) — range over names
    for (const auto& entry : fs::directory_iterator(base))
        std::cout << "  " << entry.path().filename().string()
                  << (entry.is_directory() ? "/" : "") << std::endl;

    // Go:   os.Remove(file); os.RemoveAll(base)
    fs::remove(tempFile);                       // Remove: one entry
    fs::remove_all(base);                       // RemoveAll: recursive
    std::cout << "removed " << base << ", exists: "
              << fs::exists(base) << std::endl;

    // C++ also has the ancient C pair tmpnam/tmpfile (cstdio) — tmpnam
    // is unsafe (race: name→create gap); mkdtemp/mkstemp are the
    // correct POSIX pair Go's helpers wrap. Same reason Go wraps them.
}
