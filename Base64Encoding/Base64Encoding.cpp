// This example encodes and decodes base64 — the gobyexample
// "Base64 Encoding" page.
//
// NOTE: the C++ standard library has NO base64 (and no crypto/encoding
// of any kind — Go's stdlib is huge here, C++'s is not). We pull in
// cppcodec, a real header-only library (MIT), fetched into deps/ by
// `make deps` — see the Makefile and README.md.

// Include the specific variant headers rather than base64_default_*.hpp
// (whose global `using base64 = ...` alias trips -Wshadow if aliased in main):
#include <cppcodec/base64_rfc4648.hpp>
#include <cppcodec/base64_url.hpp>

#include <cstdint>
#include <exception>
#include <iostream>
#include <string>
#include <vector>

int main() {
    using StdBase64 = cppcodec::base64_rfc4648;   // Go: base64.StdEncoding
    using UrlBase64 = cppcodec::base64_url;       // Go: base64.URLEncoding

    // Go:   data := "abc123!?$*&()'-=@~"
    // Chosen so standard (+/) and URL-safe (-_) alphabets visibly diverge:
    const std::string data = "abc123!?$*&()'-=@~";

    // Go:   sEnc := b64.StdEncoding.EncodeToString([]byte(data))
    const std::string sEnc = StdBase64::encode(data);
    std::cout << sEnc << std::endl;               // YWJjMTIzIT8kKiYoKSctPUB+

    // Go:   sDec, _ := b64.StdEncoding.DecodeString(sEnc)
    // Go's DecodeString returns ([]byte, error); cppcodec's decode()
    // returns std::vector<uint8_t> and THROWS on malformed input —
    // turning raw bytes back into std::string is explicit:
    try {
        const std::vector<uint8_t> sBytes = StdBase64::decode(sEnc);
        std::cout << std::string(sBytes.begin(), sBytes.end()) << std::endl;

        // Go:   uEnc := b64.URLEncoding.EncodeToString([]byte(data))
        const std::string uEnc = UrlBase64::encode(data);
        std::cout << uEnc << std::endl;           // YWJjMTIzIT8kKiYoKSctPUB-  (note '-' vs '+')
        const std::vector<uint8_t> uBytes = UrlBase64::decode(uEnc);
        std::cout << std::string(uBytes.begin(), uBytes.end()) << std::endl;
    } catch (const std::exception& e) {
        std::cout << "decoding error: " << e.what() << std::endl;
        return 1;
    }
}
