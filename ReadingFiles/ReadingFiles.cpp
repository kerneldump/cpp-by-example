// File reading in C++ uses `std::ifstream` from `<fstream>`, which closes its
// file descriptor automatically via RAII when it leaves scope.
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

void check(bool ok, const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}

int main() {
    std::string path = "dat";

    // C++ has no single-call `os.ReadFile` helper; constructing a `std::string`
    // from `std::istreambuf_iterator<char>` slurps the entire file into memory.
    {
        std::ifstream f(path);
        check(static_cast<bool>(f), "open " + path);
        std::string dat((std::istreambuf_iterator<char>(f)),
                         std::istreambuf_iterator<char>());
        std::cout << dat;
    }

    // Read up to 5 bytes from the start of the file and inspect `gcount()` for
    // the number of bytes actually read.
    std::ifstream f(path);
    check(static_cast<bool>(f), "open " + path);
    {
        char b1[6] = {0};
        f.read(b1, 5);
        auto n1 = f.gcount();
        std::cout << n1 << " bytes: " << b1 << std::endl;
    }

    // `seekg` repositions the input cursor (`io.SeekStart` -> `std::ios::beg`).
    f.seekg(6, std::ios::beg);
    {
        char b2[3] = {0};
        f.read(b2, 2);
        std::cout << f.gcount() << " bytes @ 6: " << b2 << std::endl;
    }

    // Save `tellg()` and restore with `seekg()` to peek ahead multiple bytes
    // without advancing the stream position (analogous to `bufio.Reader.Peek`).
    f.seekg(0, std::ios::beg);
    {
        char b4[6] = {0};
        auto pos = f.tellg();
        f.read(b4, 5);
        std::cout << f.gcount() << " bytes: " << b4 << std::endl;
        f.seekg(pos);
    }
}
