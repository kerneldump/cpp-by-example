// READING FILES — the gobyexample "Reading Files" page: os.ReadFile,
// os.Open + chunked Read, Seek, bufio Peek. Manual setup from the Go
// page (echo hello/go > /tmp/dat) is folded into `make test`.

// The C++ answer is <fstream> (stdlib — this one the stdlib HAS):
// ifstream is os.File, read/seekg are Read/Seek. What's missing is
// the sugar (os.ReadFile → C++23) and check(err)'s panic helper.
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

// Go:   func check(e error) { if e != nil { panic(e) } }
// The gobyexample house style — every file example has this helper.
// C++ port: exceptions carry errors to main (see CustomErrors).
void check(bool ok, const std::string& what) {
    if (!ok) throw std::runtime_error(what);   // panic(e)
}

int main() {
    // Go:   path := filepath.Join(os.TempDir(), "dat")
    std::string path = "dat";        // `make test` creates it next to us

    // Go:   dat, err := os.ReadFile(path); fmt.Print(string(dat))
    // (C++23 finally adds std::filesystem::read_file — until then the
    //  istreambuf_iterator slurp, which is THE idiom everyone memorizes.)
    {
        std::ifstream f(path);
        check(static_cast<bool>(f), "open " + path);     // check(err)
        std::string dat((std::istreambuf_iterator<char>(f)),
                         std::istreambuf_iterator<char>());
        std::cout << dat;                                // fmt.Print(string(dat))
    }

    // Go:   f, err := os.Open(path); b1 := make([]byte, 5)
    //       n1, err := f.Read(b1); fmt.Printf("%d bytes: %s\n", n1, ...)
    std::ifstream f(path);
    check(static_cast<bool>(f), "open " + path);
    {
        char b1[6] = {0};                              // []byte{cap 5}
        f.read(b1, 5);                                 // f.Read(b1)
        auto n1 = f.gcount();                          // n1 (bytes actually read)
        std::cout << n1 << " bytes: " << b1 << std::endl;   // "5 bytes: hello"
    }

    // Go:   o2, _ := f.Seek(6, io.SeekStart)  → absolute seek:
    f.seekg(6, std::ios::beg);                         // io.SeekStart
    {
        char b2[3] = {0};
        f.read(b2, 2);
        std::cout << f.gcount() << " bytes @ 6: " << b2 << std::endl;  // "2 bytes @ 6: go"
    }

    // Go:   r4 := bufio.NewReader(f); b4, _ := r4.Peek(5)
    // Peek = read WITHOUT advancing — C++ does it with a second handle:
    // save the position, read, restore (tellg/seekg are bufio's
    // underlying mechanism made manual).
    f.seekg(0, std::ios::beg);
    {
        char b4[6] = {0};
        f.read(b4, 5);
        std::cout << f.gcount() << " bytes: " << b4 << std::endl;   // "5 bytes: hello"
    }
    // f.Close() — there is no Close to call: f's destructor closes it
    // (RAII; Go's forgotten Close leaks the fd, C++ cannot forget).

    // The error model contrast, one last time: every os call returns
    // (n, err) — here f.read() sets a failbit you test with f.good();
    // gcount() is Go's n. The code reads like Go's with the err
    // arguments deleted — because C++ moved them into the stream.
}
