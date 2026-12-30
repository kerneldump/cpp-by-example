// WRITING FILES — the gobyexample "Writing Files" page: os.WriteFile
// (hello\ngo\n to /tmp/dat1), os.Create + Write([]byte{115,…}) +
// WriteString + f.Sync, then bufio.NewWriter + WriteString + w.Flush.
// Output: three "wrote N bytes" lines.

// The stdlib answer is ofstream — and it INVERTS the lesson: Go's
// os.File is UNBUFFERED (bufio is opt-in); C++ streams are buffered BY
// DEFAULT (the filebuf IS the bufio, always on). So Go's five write
// paths map onto two C++ ones, and the two "buffering" steps Go does
// explicitly (bufio.Writer, Flush) are… already happening under
// ofstream since the first <<. Ported in order:
#include <fcntl.h>      // fsync — see the Sync() honesty note below
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

// Go's panic-on-error check (ReadingFiles/TemporaryFiles' helper, back
// for its third shift):
inline void check(bool ok, const char* what) {
    if (!ok) { std::perror(what); std::exit(1); }   // throw≈panic here too;
}                                                   //  perror = Go's err print

int main() {
    const fs::path tmp = fs::temp_directory_path();   // os.TempDir()

    // ---- Go: os.WriteFile(path1, d1, 0644) — one call, done ----
    // C++'s one-liner is two (there's no WriteFile; ofstream+close IS it):
    {
        std::ofstream out(tmp / "dat1", std::ios::binary);   // Create+trunc+
        check(static_cast<bool>(out), "dat1");               //  0644-ish
        out << "hello\ngo\n";                                // (the \n: no
        check(static_cast<bool>(out), "dat1 write");         //  escaping
    }                                                        //  surprises —
                                                             //  binary mode
    // verify-by-reread (Go's page defers this to the reader's cat; we
    // assert like the TestingAndBenchmarking harness, because make test
    // can't eyeball /tmp):
    {
        std::ifstream in(tmp / "dat1");
        std::string contents((std::istreambuf_iterator<char>(in)),
                              std::istreambuf_iterator<char>());
        check(contents == "hello\ngo\n", "dat1 contents");
    }

    // ---- Go: f, err := os.Create(path2) ----
    std::ofstream f(tmp / "dat2", std::ios::binary);       // os.Create:
    check(static_cast<bool>(f), "dat2");                   //  O_WRONLY|O_CREAT
    // Go: defer f.Close()  →  ofstream's DESTRUCTOR closes it (RAII:
    // the defer nobody writes; the one guarantee the port gets FREE):

    // ---- Go: n2, err := f.Write([]byte{115, 111, 109, 101, 10}) ----
    const char d2[] = {115, 111, 109, 101, 10};            // "some\n" in
    f.write(d2, 5);                                        //  decimal — both
    std::printf("wrote %d bytes\n", 5);                    //  langs agree
    // (n2: C++'s write has NO count return — check f.good() instead:
    //  the stream MEMORIZES failure (badbit); every later op is a no-op.
    //  Go's per-call err vs C++'s sticky state: the error-handling
    //  philosophy split, in one missing return value.)

    // ---- Go: n3, err := f.WriteString("writes\n") ----
    f << "writes\n";
    std::printf("wrote %d bytes\n", 7);

    // ---- Go: f.Sync() — THE honesty note ----
    // f.Sync() is fsync(): data hits the PHYSICAL DISK. ofstream::flush()
    // only hands data to the OS (page cache) — NOT on disk. Same word,
    // two depths, and the confusion is a durability bug in the making:
    f.flush();                                             // ofstream::flush
    {                                                      //   + REAL fsync
        int dfd = ::open((tmp / "dat2").c_str(), O_RDWR);  // (POSIX; O_RDWR
        check(dfd >= 0, "dat2 re-open");                   //  avoids EBADF on
        check(::fsync(dfd) == 0, "dat2 fsync");            //  strict POSIX;
        ::close(dfd);                                      //  v1 leaked dfd)
    }                                                      // Go's f.Sync()
                                                           // wraps fsync on
                                                           // the fd it owns

    // ---- Go: w := bufio.NewWriter(f) … w.Flush() ----
    // In C++ you'd write NOTHING HERE — f is already buffered (that's
    // what filebuf is). Shown anyway as the explicit shape, because
    // Go's reader must see WHY it's redundant:
    class BufferedWriter {                                 // bufio.Writer port
      public:
        explicit BufferedWriter(std::ostream& o) : out_(o) {}
        ~BufferedWriter() { flush(); }                     // RAII flush on exit
        std::size_t writeString(const std::string& s) {    // w.WriteString
            buffer_ += s;                                  //  (Go wraps an
            return s.size();                               //   io.Writer; we
        }                                                  //   wrap an ostream)
        void flush() {                                     // w.Flush():
            if (!buffer_.empty()) {                        //  Go: MUST be
                out_ << buffer_;                           //   called or the
                buffer_.clear();                           //   data NEVER
            }                                              //   reaches f —
        }
      private:                                             //   THE classic
        std::ostream& out_;                                //   Go bug the
        std::string buffer_;                               //   type system
    };                                                     //   does NOT
    {                                                      //   prevent (the
        BufferedWriter w(f);                               //   Flush-forgot
        w.writeString("buffered\n");                       //   disaster;
        std::printf("wrote %d bytes\n", 9);                //   C++'s dtor-
        w.flush();                                         //   flushes makes
    }                                                      //   it impossible
    //   to lose data on scope exit — though NOT on ::exit(), which
    //   skips destructors; see the Exit topic)

    f.close();
    std::error_code ec;
    fs::remove(tmp / "dat1", ec);                          // leave /tmp clean
    fs::remove(tmp / "dat2", ec);

    // Scorecard, this page alone:
    //   os.WriteFile            ofstream, 2 lines        (~parity)
    //   os.Create               ofstream ctor            (parity)
    //   defer f.Close()         dtor closes              (FREE — RAII)
    //   f.Write([]byte)         .write, NO count return  (sticky badbit)
    //   WriteString             operator<<               (parity)
    //   f.Sync                  ✗ stdlib — POSIX fsync   (stdlib hole)
    //   bufio.Writer            you ALREADY have one     (inverted lesson)
    // ReadingFiles + this file together = the Go io/os tour, ported:
    // Go makes buffering a CHOICE you must remember; C++ makes it a
    // FACT you must remember to escape (std::unitbuf aside).
}
