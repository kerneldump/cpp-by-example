// Go's `//go:embed` directive bundles file bytes into the compiled binary.
// C++17 has no standard equivalent (`#embed`, paper P1967, was adopted into C23
// and C++26); until compilers ship `#embed`, C++ projects either read files at
// runtime or generate a C++ byte-array header at build time (e.g., `xxd -i` or
// assembler `.incbin`).
#include <cstdio>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

// Returning `std::optional<std::string>` distinguishes a missing/unopenable
// file (`std::nullopt`) from a valid 0-byte file (`""`), mirroring Go's
// `([]byte, error)` return from `os.ReadFile`.
std::optional<std::string> readFile(const std::string& path) {
    std::ifstream f(path);
    if (!f) return std::nullopt;
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

int main() {
    auto data = readFile("payload.txt");
    if (!data) {
        std::cout << "payload.txt not found — run via `make run` from this dir"
                  << std::endl;
        return 1;
    }
    std::cout << "embedded (well, READ) " << data->size() << " bytes:" << std::endl;
    std::cout << *data;

    // Verify that an empty file and a missing file do not conflate.
    std::FILE* probe = std::fopen("empty-probe", "w");
    if (probe) std::fclose(probe);
    std::cout << "0-byte file:  "
              << (readFile("empty-probe") ? "found, 0 bytes" : "NOT FOUND")
              << std::endl;
    std::remove("empty-probe");
    std::cout << "missing file: "
              << (readFile("no-such-file") ? "found" : "NOT FOUND")
              << std::endl;
}
