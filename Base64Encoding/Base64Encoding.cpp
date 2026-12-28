// This example encodes and decodes base64 — the gobyexample
// "Base64 Encoding" page.
//
// NOTE: the C++ standard library has NO base64 (and no crypto/encoding
// of any kind — Go's stdlib is huge here, C++'s is not). We pull in
// cppcodec, a real header-only library (MIT), fetched into deps/ by
// `make deps` — see the Makefile and cpp/README.md.

// The "default" alias = RFC 4648 alphabet with standard padding,
// i.e. Go's base64.StdEncoding.
#include <cstdint>
#include <cppcodec/base64_default_rfc4648.hpp>

#include <iostream>
#include <string>

int main() {
    using base64 = cppcodec::base64_rfc4648;

    // Go:   encoding := base64.StdEncoding.EncodeToString(bytes)
    // encode() takes any byte range; a std::string works directly.
    const std::string s = "hello world";
    const std::string encoded = base64::encode(s);
    std::cout << "encoded string " << s << " to: " << encoded << std::endl;
    // aGVsbG8gd29ybGQ=  — identical to Go's StdEncoding output (same RFC)

    // Go:   decoded, err := base64.StdEncoding.DecodeString(encoded)
    // Go's DecodeString returns []byte; cppcodec's decode() returns
    // std::vector<uint8_t> — the C++ answer to "a pile of bytes".
    // Turning bytes back into TEXT is your explicit choice (here:
    // straight to std::string), NOT automatic like Go's string([]byte).
    //
    // Go reports bad input as an error value; C++ THROWS instead —
    // the first real taste of Go-error vs C++-exception philosophy.
    try {
        const std::vector<uint8_t> bytes = base64::decode(encoded);
        const std::string decoded(bytes.begin(), bytes.end());  // bytes → text
        std::cout << "decoded string " << encoded << " to: " << decoded << std::endl;
    } catch (const std::exception& e) {
        // Go equivalent of checking `if err != nil` after DecodeString.
        std::cout << "decoding error: " << e.what() << std::endl;
    }

    // (Go's RawURLEncoding / URLEncoding equivalents in cppcodec are
    // base64_default_url_unpadded.hpp / base64_default_url.hpp —
    // swap the include and the using-declaration.)
}
