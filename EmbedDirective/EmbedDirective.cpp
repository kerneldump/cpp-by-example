// This example covers Go's //go:embed directive — putting a file's
// bytes into the binary at BUILD time and reading them as a string at
// runtime, zero filesystem access.

// VERDICT FIRST: there is NO standard equivalent. `//go:embed` is a Go
// compiler feature; the C++ stdlib (through C++23) has nothing like
// it — proposals exist (std::embed / P2552) but none has been adopted.
// This example says so and shows the two real-world workarounds.

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

// ---------------------------------------------------------------------------
// Workaround 1 (shown running below): read the file at RUNTIME.
// Simple, but NOT what embed does — the file must exist on disk next
// to the binary at run time, which is exactly the deployment pain
// //go:embed was invented to remove (Go binaries are single-file).
std::string readFile(const std::string& path) {
    std::ifstream f(path);
    if (!f) return "";                    // Go: if err != nil { ... }
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// ---------------------------------------------------------------------------
// Workaround 2 (the true embed equivalent, described): BUILD-TIME code
// generation. A build step converts the file to a C++ array literal —
// what `xxd -i file > file.h` does on the command line, then:
//     #include "payload.h"
//     std::string payload{reinterpret_cast<const char*>(payload_txt),
//                         payload_txt_len};
// The Makefile grows a rule like:
//     payload.h: payload.txt ; xxd -i $< > $@
// CMake does it more cleanly (target_sources with .S/.S declarations,
// or embed_file() in newer toolchains) — hence the "use CMake" jokes.
// MSVC's #embed competitor RCDATA resources and g++'s -include-binary
// linker tricks are the OS-native versions of the same idea.

int main() {
    // For a learning example, running from the topic directory is fine,
    // so workaround 1's "file next to the binary" condition holds:
    //   make run            (cwd == this topic dir)
    std::string data = readFile("payload.txt");
    if (data.empty()) {
        std::cout << "payload.txt not found — run via `make run` from this dir"
                  << std::endl;
        return 1;
    }
    std::cout << "embedded (well, READ) " << data.size() << " bytes:" << std::endl;
    std::cout << data;

    // The Go line this whole file stands in for:
    //     //go:embed payload.txt
    //     var payload string
    // Until std::embed lands, "the bytes travel with the binary" means
    // codegen — or just shipping the data file next to the executable.
}
