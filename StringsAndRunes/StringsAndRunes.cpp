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
    // Go's utf8.DecodeRune accepts ONLY the unique minimal form: overlongs,
    // UTF-16 surrogates D800–DFFF, and anything >U+10FFFF come back as
    // (RuneError, 1). v1 checked lead-byte prefixes + continuation BITS
    // only, so 0xC0 0x80 “decoded” to U+0000 and 0xED 0xA0 0x80 “worked”
    // — the exact class of bug UTF-8 security reviews exist for.
    if ((b & 0xE0) == 0xC0 && cont(1)) {          // 2-byte (C0/C1 leads are
        char32_t cp = (static_cast<char32_t>(b & 0x1F) << 6) |
                       static_cast<char32_t>(static_cast<unsigned char>(s[i + 1]) & 0x3F);
        if (cp >= 0x80) return {cp, 2};       // else: OVERLONG (C0 80 → U+0000)
        return {0xFFFD, 1};
    }
    if ((b & 0xF0) == 0xE0 && cont(1) && cont(2)) {      // 3-byte — THE
        char32_t cp = (static_cast<char32_t>(b & 0x0F) << 12) |                 // UTF-8
                      (static_cast<char32_t>(static_cast<unsigned char>(s[i + 1]) & 0x3F) << 6) |
                       static_cast<char32_t>(static_cast<unsigned char>(s[i + 2]) & 0x3F);
        if (cp >= 0x800 && (cp < 0xD800 || cp > 0xDFFF))  // overlong AND the
            return {cp, 3};                     //  surrogates D800–DFFF out;
        return {0xFFFD, 1};                     //   Go rejects both outright
    }
    if ((b & 0xF8) == 0xF0 && cont(1) && cont(2) && cont(3)) {   // 4-byte
        char32_t cp = (static_cast<char32_t>(b & 0x07) << 18) |                 // the one
                      (static_cast<char32_t>(static_cast<unsigned char>(s[i + 1]) & 0x3F) << 12) |
                      (static_cast<char32_t>(static_cast<unsigned char>(s[i + 2]) & 0x3F) << 6) |
                       static_cast<char32_t>(static_cast<unsigned char>(s[i + 3]) & 0x3F);
        if (cp >= 0x10000 && cp <= 0x10FFFF)    // reject overlong AND past-EOF:
            return {cp, 4};                     //  v1 “decoded” F7 BF BF BF
        return {0xFFFD, 1};                     //   as U+1FFFFF — no.
    }
    return {0xFFFD, 1};                                              // bad rune
}

// Go's examineRune(r rune) — comparison against 'ส' is comparison
// against a CODE POINT. Plain 'ส' in C++ is an ill-formed/multichar
// narrow literal (and C++17's u8'x' allows single-byte ASCII only);
// C++11's U'ส' (char32_t UTF-32 literal, U+0E2A) IS Go's rune literal:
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
        // %04X wants an unsigned int; char32_t is uint_least32_t, which
        // is unsigned long on some ABIs — passing it uncast is UB there.
        std::printf("U+%04X '", static_cast<unsigned>(r.value));   // Go's %#U:
        std::cout.write(s.data() + idx, r.width);      // U+0E2A 'ส'
        std::printf("' starts at %zu\n", idx);
        idx += r.width;                                //   (idx advances by
    }                                                  //    WIDTH, not 1)

    // Go:   for i, w := 0, 0; ... { DecodeRuneInString(s[i:]); examineRune(…) }
    std::cout << std::endl << "Using DecodeRuneInString" << std::endl;
    for (size_t i = 0, w = 0; i < s.size(); i += w) {
        Rune r = decodeRune(s, i);                     // utf8.DecodeRuneInString
        std::printf("U+%04X '", static_cast<unsigned>(r.value));
        std::cout.write(s.data() + i, r.width);
        std::printf("' starts at %zu\n", i);
        w = r.width;                                   // w = width (Go's loop
        examineRune(r.value);                          //   variable w — ported)
    }

    // Go's decoder REJECTS what v1 of this one accepted — see the range
    // checks in decodeRune. utf8.DecodeRune on these three inputs returns
    // (RuneError, 1); ours now returns {0xFFFD, 1} identically:
    for (const char* bad : {"\xC0\x80",              // overlong U+0000
                            "\xED\xA0\x80",          // surrogate half
                            "\xF7\xBF\xBF\xBF"}) {    // past U+10FFFF
        Rune r = decodeRune(bad, 0);
        std::printf("reject %zd-byte input → U+%04X width %d (Go: RuneError)\n",
                    std::char_traits<char>::length(bad),
                    static_cast<unsigned>(r.value), r.width);
    }

    // What you ship in real code instead of the decoder above:
    //   utfcpp (header-only, github.com/nemtrif/utfcpp) — utf8::next/
    //   utf8::distance == DecodeRuneInString/RuneCount exactly;
    //   or ICU (full Unicode: case, collation, widths — the whole Go
    //   unicode/ package family). The lesson this page teaches in C++
    //   is louder than in Go: TEXT vs BYTES is not an edge case, it is
    //   two different types — Go merged them into string+range, C++
    //   keeps them apart and charges you for the merge.
}
