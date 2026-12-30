// SHA256 HASHES — the gobyexample "SHA256 Hashes" page: sha256.New(),
// h.Write(s), h.Sum(nil), printf("%x", bs).

// stdlib verdict: C++ has NO hashing in the standard library — none.
// Not SHA, not CRC, not even a string hash you can depend on
// (std::hash is unspecified and NOT for persistence — the classic
// "stored hashes stopped matching after a compiler upgrade" incident).
// Go ships crypto/* in the stdlib; C++'s answer is OpenSSL (libcrypto)
// or a small vendored implementation. We vendor Brad Conte's
// public-domain sha256.c (`make deps` curls two files) — the same
// decision Go devs make when they don't want an OpenSSL link.
//
// The API maps 1:1 onto Go's hash.Hash streaming shape:
//   sha256.New()      → SHA256_CTX ctx; sha256_init(&ctx)
//   h.Write(bytes)    → sha256_update(&ctx, bytes, n)
//   h.Sum(nil)        → sha256_final(&ctx, out)      (Sum appends; final writes)
#include <cstring>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

extern "C" {
#include "sha256.h"        // vendored C header: deps/crypto-algorithms/ (make deps)
}

// Go:   bs := h.Sum(nil); fmt.Printf("%x\n", bs) — the %x hex-dump idiom.
// C++ has no %x for byte slices; the stringstream+hex+setw formatter
// below is the snippet every C++ codebase carries (or fmt::format("{:x}")).
std::string hex(const BYTE* data, size_t n) {
    std::ostringstream os;
    os << std::hex << std::setfill('0');
    for (size_t i = 0; i < n; ++i)
        os << std::setw(2) << static_cast<unsigned>(data[i]);
    return os.str();
}

// One-shot convenience (Go has no stdlib one-shot either — you always
// New/Write/Sum; the community libs add Sum256 helpers like this):
std::string sha256Hex(const std::string& s) {
    SHA256_CTX ctx;
    sha256_init(&ctx);                       // := sha256.New()
    sha256_update(&ctx,                       // h.Write([]byte(s))
                  reinterpret_cast<const BYTE*>(s.data()), s.size());
    BYTE bs[SHA256_BLOCK_SIZE];               // bs := h.Sum(nil)
    sha256_final(&ctx, bs);
    return hex(bs, SHA256_BLOCK_SIZE);        // fmt.Printf("%x", bs)
}

int main() {
    std::string s = "sha256 this string";     // s := "sha256 this string"

    std::cout << s << std::endl;
    std::cout << sha256Hex(s) << std::endl;
    // 1af1dfa857bf1d8814fe1af8983c18080019922e557f15a8a0d3db739d77aacb
    // (verify: printf 'sha256 this string' | sha256sum — matches)

    // The STREAMING shape is the point of Go's h.Write API (hash a
    // 10 GB file without loading it) — C++'s port is the same three
    // calls around a read loop:
    SHA256_CTX ctx;                            // hash.Hash interface in
    sha256_init(&ctx);                         // spirit: init/update/final
    for (const std::string chunk : {"chunk1", "chunk2"}) {   // two Writes
        sha256_update(&ctx, reinterpret_cast<const BYTE*>(chunk.data()),
                      chunk.size());
    }
    BYTE out[SHA256_BLOCK_SIZE];
    sha256_final(&ctx, out);
    std::cout << "chunk1chunk2: " << hex(out, SHA256_BLOCK_SIZE) << std::endl;
    // (== sha256Hex("chunk1chunk2") — update is associative, which is
    //  WHY the Write-based API exists.)

    // What you'd use in production instead of the vendored file:
    // OpenSSL:  #include <openssl/evp.h>, EVP_Digest(...) one call, or
    //           EVP_DigestInit/Update/Final for streaming — link
    //           -lcrypto. Every OS ships libcrypto (macOS: LibreSSL,
    //           Linux: OpenSSL) so the "portable dep" is basically free
    //           — except for the build flag dance on each platform.
    // For the OTHER Go crypto packages (sha512, md5, hmac, aes): same
    // story — vendored or OpenSSL, never std::hash, never DIY.
}
