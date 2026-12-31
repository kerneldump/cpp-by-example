// C++ has no base64 codec in its standard library, so we use header-only
// `cppcodec` (fetched via `make deps`) for both standard RFC 4648 and URL-safe
// base64 encoding.
#include <cppcodec/base64_rfc4648.hpp>
#include <cppcodec/base64_url.hpp>

#include <cstdint>
#include <exception>
#include <iostream>
#include <string>
#include <vector>

int main() {
    using StdBase64 = cppcodec::base64_rfc4648;
    using UrlBase64 = cppcodec::base64_url;

    // This input exercises bytes where standard (`+/`) and URL-safe (`-_`)
    // alphabets differ.
    const std::string data = "abc123!?$*&()'-=@~";

    // Encode with `StdBase64` (`base64.StdEncoding.EncodeToString`).
    const std::string sEnc = StdBase64::encode(data);
    std::cout << sEnc << std::endl;

    // `decode` returns `std::vector<uint8_t>` and throws on malformed input
    // instead of returning Go's `([]byte, error)` pair.
    try {
        const std::vector<uint8_t> sBytes = StdBase64::decode(sEnc);
        std::cout << std::string(sBytes.begin(), sBytes.end()) << std::endl;

        // URL-safe base64 (`base64.URLEncoding`) swaps `+` and `/` for `-` and `_`.
        const std::string uEnc = UrlBase64::encode(data);
        std::cout << uEnc << std::endl;
        const std::vector<uint8_t> uBytes = UrlBase64::decode(uEnc);
        std::cout << std::string(uBytes.begin(), uBytes.end()) << std::endl;
    } catch (const std::exception& e) {
        std::cout << "decoding error: " << e.what() << std::endl;
        return 1;
    }
}
