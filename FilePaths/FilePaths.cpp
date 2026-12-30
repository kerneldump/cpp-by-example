// FILE PATHS — splitting, joining, cleaning path strings — the
// gobyexample "File Paths" page (filepath.Base/Dir/Ext/IsAbs/Join/Clean/Split).

// Go's filepath package ≈ std::filesystem::path (C++17 stdlib). This
// is one of C++'s better catch-up stories: every function on the Go
// page has a path member, though two differ interestingly (noted).
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

int main() {
    fs::path p{"testdir/subdir1/subdir2/subdir3/file.ext"};

    // Go:   filepath.Base(p)    → "file.ext"
    std::cout << p.filename().string() << " Base: file.ext" << std::endl;

    // Go:   filepath.Dir(p)     → "testdir/subdir1/subdir2/subdir3"
    std::cout << p.parent_path().string() << " Dir: ..." << std::endl;

    // Go:   filepath.Ext(p)     → ".ext"   (includes the dot — same in C++)
    std::cout << p.extension().string() << " Ext: .ext" << std::endl;

    // Go:   filepath.IsAbs("/a/b")  → true
    fs::path abs{"/a/b"}, rel{"a/b"};
    std::cout << std::boolalpha
              << abs.is_absolute() << " IsAbs /a/b" << std::endl;
    std::cout << rel.is_absolute() << " IsAbs a/b" << std::endl;

    // Go:   filepath.Join(dir, "file.ext")   — the "/" operator does it
    fs::path joined = fs::path{"testdir"} / "subdir" / "file.ext";
    std::cout << joined.string() << " Join" << std::endl;
    // The operator/ overload is nicer than both Go's Join and Python's
    // os.path.join — paths are a TYPE, so / means / on paths. (Same
    // trick as std::chrono's operator""s: operators as documentation.)

    // Go:   filepath.Clean("a/b/../c") → "a/c" — lexically_normal does
    // the same PURELY TEXTUALLY (no filesystem touch), like Go's Clean.
    fs::path messy{"a/b/../c"};
    std::cout << messy.lexically_normal().string() << " Clean" << std::endl;
    // fs::weakly_canonical is the sibling that DOES resolve symlinks and
    // requires the file to exist — the "I mean it" version.

    // Go:   filepath.Split("a/b/c") → dir "a/b/", file "c" (pair)
    // Go returns (dir, file); C++ HAS pairs and tuples — see
    // MultipleReturnValues — but <filesystem> hands you two MEMBERS
    // instead, which beats constructing a throwaway tuple:
    std::cout << "Split: dir=" << p.parent_path().string() << "/"
              << " file=" << p.filename().string() << std::endl;

    // GOTCHA shared with Go — Ext on "file" with no dot → "" (both);
    // and on ".hidden", Go's Ext gives "" but C++ gives ".hidden"?? No:
    // C++'s extension() on ".hidden" is "" too (leading dot = stem).
    // Worth testing yourself — path edge cases are 90% of real bugs.
}
