// STRINGS AND RUNES — the gobyexample "Strings and Runes" page:
// "สวัสดี" len (bytes) vs rune count, byte dump, DecodeRuneInString
// loop, examineRune.

// C++ strings ARE byte slices (Go's string is too — len(s) matches!),
// but there is NO rune type you can range over: UTF-8 decode is
// hand-rolled (utfcpp / ICU / (C++20 char8_t + codecvt-deprecated) are
// the library answers; Go bakes it into the language: for-range DECODES).
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <string>

// Go's rune = Unicode code point (int32). Our port's DecodeRuneInString:
struct Rune {
    char32_t value;      // Go's rune
    int width;           // bytes consumed (utf8.RuneLen)
};
Rune decodeRune(const std::string& s, size_t i) {
    unsigned char b = static_cast<unsigned char>(s[i]);
    auto cont = [&](size_t k) {                       // continuation byte 10xxxxxx
        return i + k < s.size() &&                     // (bounds check the
               (static_cast<unsigned char>(s[i + k]) & 0xC0) == 0x80;  //  Go version
    };                                                //  gets from slicing)
    if (b < 0x80) return {static_cast<char32_t>(b), 1};                    // ASCII
    if ((b & 0xE0) == 0xC0 && cont(1))                                     // 2-byte
        return {(static_cast<char32_t>(b & 0x1F) << 6) |
                static_cast<char32_t>(s[i + 1] & 0x3F), 2};
    if ((b & 0xF0) == 0xE0 && cont(1) && cont(2))                       // 3-byte
        return {(static_cast<char32_t>(b & 0x0F) << 12) |                  // THE
                (static_cast<char32_t>(s[i + 1] & 0x3F) << 6) |            // UTF-8
                static_cast<char32_t>(s[i + 2] & 0x3F), 3};                // bit
    if ((b & 0xF8) == 0xF0 && cont(1) && cont(2) && cont(3))        // 4-byte
        return {(static_cast<char32_t>(b & 0x07) << 18) |                  // layout,
                (static_cast<char32_t>(s[i + 1] & 0x3F) << 12) |           // the one
                (static_cast<char32_t>(s[i + 2] & 0x3F) << 6) |           // Go's
                static_cast<char32_t>(s[i + 3] & 0x3F), 4};               // range
    return {0xFFFD, 1};                                              // bad rune
}

// Go's examineRune(r rune) — comparison against 'ส' is comparison
// against a CODE POINT; spelled U+0E2A in our port (C++ has no 'ส' char
// literal in a portable way — C++20 adds u8'' / char8_t improvements):
void examineRune(char32_t r) {
    if (r == U't') std::cout << "found tee" << std::endl;
    else if (r == U'ส') std::cout << "found so sua" << std::endl;
}

int main() {
    const std::string s = "สวัสดี";                    // const s = "สวัสดี"

    // Go:   fmt.Println("Len:", len(s))  — BYTES in Go too (18)
    std::cout << "Len: " << s.size() << std::endl;     // both languages:
                                                       // len() = bytes.
    // Go:   for i := 0; i < len(s); i++ { fmt.Printf("%x ", s[i]) }
    for (size_t i = 0; i < s.size(); ++i)              // byte dump: the same
        std::printf("%02x ", static_cast<unsigned char>(s[i]));
    std::cout << std::endl;                            // e0 b8 aa e0 b8 ...

    // Go:   utf8.RuneCountInString(s)                  → 6
    int runes = 0;
    for (size_t i = 0; i < s.size(); ) runes++, i += decodeRune(s, i).width;
    std::cout << "Rune count: " << runes << std::endl; // hand-rolled decode
                                                       // loop = utf8 package

    // Go:   for idx, runeValue := range s { fmt.Printf("%#U starts at %d\n",…) }
    // THE range-decodes-UTF-8 feature — C++'s for-range gives BYTES; the
    // decode loop is the port:
    std::cout << std::endl;
    for (size_t idx = 0; idx < s.size(); ) {
        Rune r = decodeRune(s, idx);
        std::printf("U+%04X '", r.value);              // Go's %#U:
        std::cout.write(s.data() + idx, r.width);      // U+0E2A 'ส'
        std::printf("' starts at %zu\n", idx);
        idx += r.width;                                //   (idx advances by
    }                                                  //    WIDTH, not 1)

    // Go:   for i, w := 0, 0; ... { DecodeRuneInString(s[i:]); examineRune(…) }
    std::cout << std::endl << "Using DecodeRuneInString" << std::endl;
    for (size_t i = 0, w = 0; i < s.size(); i += w) {
        Rune r = decodeRune(s, i);                     // utf8.DecodeRuneInString
        std::printf("U+%04X '", r.value);
        std::cout.write(s.data() + i, r.width);
        std::printf("' starts at %zu\n", i);
        w = r.width;                                   // w = width (Go's loop
        examineRune(r.value);                          //   variable w — ported)
    }

    // What you ship in real code instead of the decoder above:
    //   utfcpp (header-only, github.com/nemf/cpputf8) — utf8::next/
    //   utf8::distance == DecodeRuneInString/RuneCount exactly;
    //   or ICU (full Unicode: case, collation, widths — the whole Go
    //   unicode/ package family). The lesson this page teaches in C++
    //   is louder than in Go: TEXT vs BYTES is not an edge case, it is
    //   two different types — Go merged them into string+range, C++
    //   keeps them apart and charges you for the merge.
}
