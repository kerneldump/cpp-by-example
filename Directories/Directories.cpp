// C++17 `<filesystem>` covers most directory operations from Go's `os` package
// (`directory_iterator`, `file_size`, `remove_all`), paired with POSIX
// `mkdtemp` (`<unistd.h>`) for unique temporary directories.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <unistd.h>

namespace fs = std::filesystem;

int main() {
    // `mkdtemp` replaces `XXXXXX` in place and returns `nullptr` on failure.
    char tmpl[] = "/tmp/dir-XXXXXX";
    const char* base = ::mkdtemp(tmpl);
    if (!base) { std::perror("mkdtemp"); return 1; }
    std::cout << "created temp dir: " << base << std::endl;

    fs::path tempFile = fs::path(base) / "file-1";
    { std::ofstream(tempFile) << "hello"; }
    std::cout << "created temp file: " << tempFile.string() << std::endl;

    { std::ofstream out{fs::path(base) / "test.txt"}; out << "hello world"; }

    // Read a whole file into `std::string` via `istreambuf_iterator`.
    std::ifstream r{fs::path(base) / "test.txt"};
    std::string contents((std::istreambuf_iterator<char>(r)),
                          std::istreambuf_iterator<char>());
    std::cout << "read: " << contents << std::endl;

    // Passing `std::error_code` selects the non-throwing `<filesystem>`
    // overloads, matching Go's `(info, err)` style.
    std::error_code ec;
    auto size = fs::file_size(fs::path(base) / "test.txt", ec);
    if (ec) { std::cerr << "stat: " << ec.message() << "\n"; return 1; }
    bool isDir = fs::is_directory(fs::path(base) / "test.txt", ec);
    std::cout << std::boolalpha
              << "size: " << size << " bytes, is dir: " << isDir << std::endl;

    // Iterate directory entries (`os.ReadDir`).
    for (const auto& entry : fs::directory_iterator(base))
        std::cout << "  " << entry.path().filename().string()
                  << (entry.is_directory() ? "/" : "") << std::endl;

    // Remove a single entry (`os.Remove`) and a directory tree (`os.RemoveAll`).
    fs::remove(tempFile);
    fs::remove_all(base);
    std::cout << "removed " << base << ", exists: "
              << fs::exists(base) << std::endl;
}
