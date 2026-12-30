// This example covers Go's //go:embed directive — putting a file's
// bytes into the binary at BUILD time and reading them as a string at
// runtime, zero filesystem access.

// VERDICT FIRST: `//go:embed` is a Go COMPILER feature; until recently
// the C++ stdlib had nothing like it. `#embed` (paper P1967) was
// adopted into C23 and is on track for C++26 — until your compiler
// ships it, this example shows the two real-world workarounds.
// This example says so and shows the two real-world workarounds.

#include <cstdio>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

// ---------------------------------------------------------------------------
// Workaround 1 (shown running below): read the file at RUNTIME.
// Simple, but NOT what embed does — the file must exist on disk next
// to the binary at run time, which is exactly the deployment pain
// //go:embed was invented to remove (Go binaries are single-file).
std::optional<std::string> readFile(const std::string& path) {
    std::ifstream f(path);
    if (!f) return std::nullopt;          // Go: return nil, err — v1
    std::ostringstream ss;                //  returned "" here, which made
    ss << f.rdbuf();                      //  a ZERO-BYTE file look exactly
    return ss.str();                      //  like a MISSING one (Go's
}                                         //  ([]byte, error) never conflates
                                          //  them: err says "no file",
                                          //  len(b)==0 says "empty file")

// ---------------------------------------------------------------------------
// Workaround 2 (the true embed equivalent, described): BUILD-TIME code
// generation. A build step converts the file to a C++ array literal —
// what `xxd -i file > file.h` does on the command line, then:
//     #include "payload.h"
//     std::string payload{reinterpret_cast<const char*>(payload_txt),
//                         payload_txt_len};
// The Makefile grows a rule like:
//     payload.h: payload.txt ; xxd -i $< > $@
// CMake does it more cleanly (enable_language(ASM) plus a .S file with
// the assembler's .incbin directive) — hence the "use CMake" jokes.
// The OS-native versions of the same idea: MSVC RCDATA resources, and
// GNU ld's binary input format (ld -b binary / objcopy
// --input-target=binary) — the linker reads the file as raw data.

int main() {
    // For a learning example, running from the topic directory is fine,
    // so workaround 1's "file next to the binary" condition holds:
    //   make run            (cwd == this topic dir)
    auto data = readFile("payload.txt");
    if (!data) {                          // nullopt = could not OPEN, not
        std::cout << "payload.txt not found — run via `make run` from this dir"
                  << std::endl;           //  "empty" — the whole point of
        return 1;                         //  the optional return
    }
    std::cout << "embedded (well, READ) " << data->size() << " bytes:" << std::endl;
    std::cout << *data;

    // The distinction v1 could not make, demonstrated (a 0-byte
    // payload.txt used to print "not found"):
    std::FILE* probe = std::fopen("empty-probe", "w");   // create 0 bytes
    if (probe) std::fclose(probe);
    std::cout << "0-byte file:  " << (readFile("empty-probe") ? "found, 0 bytes"
                                                              : "NOT FOUND")
              << std::endl;
    std::remove("empty-probe");
    std::cout << "missing file: " << (readFile("no-such-file") ? "found"
                                                                : "NOT FOUND")
              << std::endl;

    // The Go line this whole file stands in for:
    //     //go:embed payload.txt
    //     var payload string
    // Until std::embed lands, "the bytes travel with the binary" means
    // codegen — or just shipping the data file next to the executable.
}
