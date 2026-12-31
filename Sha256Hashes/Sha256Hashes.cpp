// The C++ standard library includes no cryptographic hashing (`std::hash` is
// non-cryptographic and implementation-defined). Projects link OpenSSL
// (`-lcrypto`) or vendor a small implementation such as Brad Conte's
// public-domain SHA-256 (`make deps`).
#include <cstring>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

extern "C" {
#include "sha256.h"
}

std::string hex(const BYTE* data, size_t n) {
    std::ostringstream os;
    os << std::hex << std::setfill('0');
    for (size_t i = 0; i < n; ++i)
        os << std::setw(2) << static_cast<unsigned>(data[i]);
    return os.str();
}

// `sha256_init` / `sha256_update` / `sha256_final` mirror Go's streaming
// `sha256.New()` / `h.Write(...)` / `h.Sum(nil)` interface.
std::string sha256Hex(const std::string& s) {
    SHA256_CTX ctx;
    sha256_init(&ctx);
    sha256_update(&ctx, reinterpret_cast<const BYTE*>(s.data()), s.size());
    BYTE bs[SHA256_BLOCK_SIZE];
    sha256_final(&ctx, bs);
    return hex(bs, SHA256_BLOCK_SIZE);
}

int main() {
    std::string s = "sha256 this string";
    std::cout << s << std::endl;
    std::cout << sha256Hex(s) << std::endl;

    // Streaming multiple chunks produces the same digest as hashing the
    // concatenated input in one buffer.
    SHA256_CTX ctx;
    sha256_init(&ctx);
    for (const std::string chunk : {"chunk1", "chunk2"}) {
        sha256_update(&ctx, reinterpret_cast<const BYTE*>(chunk.data()),
                      chunk.size());
    }
    BYTE out[SHA256_BLOCK_SIZE];
    sha256_final(&ctx, out);
    std::cout << "chunk1chunk2: " << hex(out, SHA256_BLOCK_SIZE) << std::endl;
}
