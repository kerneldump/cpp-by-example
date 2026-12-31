// Both Go's `string` and C++'s `std::string` store raw byte sequences. While
// Go's `for ... range` decodes UTF-8 runes automatically, C++ iterates over
// `char` bytes unless you decode code points (`char32_t`) explicitly or use a
// Unicode library such as `utfcpp` or ICU.
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <string>

struct Rune {
    char32_t value;
    int width;
};

// `decodeRune` mirrors `utf8.DecodeRuneInString`, validating minimal UTF-8
// encodings and returning `{U+FFFD, 1}` (`utf8.RuneError`) for overlong
// sequences, UTF-16 surrogates (`U+D800`..`U+DFFF`), or values above `U+10FFFF`.
Rune decodeRune(const std::string& s, size_t i) {
    unsigned char b = static_cast<unsigned char>(s[i]);
    auto cont = [&](size_t k) {
        return i + k < s.size() &&
               (static_cast<unsigned char>(s[i + k]) & 0xC0) == 0x80;
    };
    if (b < 0x80) return {static_cast<char32_t>(b), 1};
    auto ubyte = [&](size_t k) -> char32_t {
        return static_cast<char32_t>(static_cast<unsigned char>(s[i + k]) & 0x3F);
    };
    if ((b & 0xE0) == 0xC0 && cont(1)) {
        char32_t cp = (static_cast<char32_t>(b & 0x1F) << 6) | ubyte(1);
        if (cp >= 0x80) return {cp, 2};
        return {0xFFFD, 1};
    }
    if ((b & 0xF0) == 0xE0 && cont(1) && cont(2)) {
        char32_t cp = (static_cast<char32_t>(b & 0x0F) << 12) |
                      (ubyte(1) << 6) | ubyte(2);
        if (cp >= 0x800 && (cp < 0xD800 || cp > 0xDFFF))
            return {cp, 3};
        return {0xFFFD, 1};
    }
    if ((b & 0xF8) == 0xF0 && cont(1) && cont(2) && cont(3)) {
        char32_t cp = (static_cast<char32_t>(b & 0x07) << 18) |
                      (ubyte(1) << 12) | (ubyte(2) << 6) | ubyte(3);
        if (cp >= 0x10000 && cp <= 0x10FFFF)
            return {cp, 4};
        return {0xFFFD, 1};
    }
    return {0xFFFD, 1};
}

// `U'...'` produces a `char32_t` UTF-32 code-point literal, matching Go's
// rune literals.
void examineRune(char32_t r) {
    if (r == U't') std::cout << "found tee" << std::endl;
    else if (r == U'ส') std::cout << "found so sua" << std::endl;
}

int main() {
    const std::string s = "สวัสดี";

    // `s.size()` returns the byte length (18), just like Go's `len(s)`.
    std::cout << "Len: " << s.size() << std::endl;

    for (size_t i = 0; i < s.size(); ++i)
        std::printf("%02x ", static_cast<unsigned char>(s[i]));
    std::cout << std::endl;

    // Count decoded runes (`utf8.RuneCountInString(s)` -> 6).
    int runes = 0;
    for (size_t i = 0; i < s.size(); ) runes++, i += decodeRune(s, i).width;
    std::cout << "Rune count: " << runes << std::endl;

    // Step through `s` by `r.width` bytes to print each code point and its
    // starting byte offset, matching `for idx, runeValue := range s`.
    std::cout << std::endl;
    for (size_t idx = 0; idx < s.size(); ) {
        Rune r = decodeRune(s, idx);
        std::printf("U+%04X '", static_cast<unsigned>(r.value));
        std::cout.write(s.data() + idx, r.width);
        std::printf("' starts at %zu\n", idx);
        idx += r.width;
    }

    // Explicitly track `w = r.width` and pass each decoded code point to
    // `examineRune`.
    std::cout << std::endl << "Using DecodeRuneInString" << std::endl;
    for (size_t i = 0, w = 0; i < s.size(); i += w) {
        Rune r = decodeRune(s, i);
        std::printf("U+%04X '", static_cast<unsigned>(r.value));
        std::cout.write(s.data() + i, r.width);
        std::printf("' starts at %zu\n", i);
        w = r.width;
        examineRune(r.value);
    }

    // Malformed sequences return `{0xFFFD, 1}` just like `utf8.DecodeRune`.
    for (const char* bad : {"\xC0\x80", "\xED\xA0\x80", "\xF7\xBF\xBF\xBF"}) {
        Rune r = decodeRune(bad, 0);
        std::printf("reject %zd-byte input → U+%04X width %d (Go: RuneError)\n",
                    std::char_traits<char>::length(bad),
                    static_cast<unsigned>(r.value), r.width);
    }
}
