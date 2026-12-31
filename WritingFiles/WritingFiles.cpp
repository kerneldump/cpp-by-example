// Unlike Go's unbuffered `os.File` (where `bufio.Writer` is opt-in), C++
// `std::ofstream` buffers in userspace by default. Reaching physical disk like
// Go's `f.Sync()` requires flushing the stream and calling POSIX `fsync`.
#include <fcntl.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

inline void check(bool ok, const char* what) {
    if (!ok) { std::perror(what); std::exit(1); }
}

int main() {
    const fs::path tmp = fs::temp_directory_path();

    // Write a string directly to a file (`os.WriteFile`) and verify by reading
    // it back.
    {
        std::ofstream out(tmp / "dat1", std::ios::binary);
        check(static_cast<bool>(out), "dat1");
        out << "hello\ngo\n";
        check(static_cast<bool>(out), "dat1 write");
    }
    {
        std::ifstream in(tmp / "dat1");
        std::string contents((std::istreambuf_iterator<char>(in)),
                              std::istreambuf_iterator<char>());
        check(contents == "hello\ngo\n", "dat1 contents");
    }

    // Open a file for incremental writes (`os.Create`); `f`'s destructor closes
    // it automatically at scope exit.
    std::ofstream f(tmp / "dat2", std::ios::binary);
    check(static_cast<bool>(f), "dat2");

    const char d2[] = {115, 111, 109, 101, 10};  // "some\n"
    f.write(d2, 5);
    std::printf("wrote %d bytes\n", 5);

    f << "writes\n";
    std::printf("wrote %d bytes\n", 7);

    // `f.flush()` pushes userspace buffer bytes to the OS page cache; POSIX
    // `fsync` flushes the OS cache to storage (`f.Sync()`).
    f.flush();
    {
        int dfd = ::open((tmp / "dat2").c_str(), O_RDWR);
        check(dfd >= 0, "dat2 re-open");
        check(::fsync(dfd) == 0, "dat2 fsync");
        ::close(dfd);
    }

    // `std::ofstream` is already buffered, though a custom RAII wrapper can
    // batch writes and flush automatically in its destructor.
    class BufferedWriter {
      public:
        explicit BufferedWriter(std::ostream& o) : out_(o) {}
        ~BufferedWriter() { flush(); }
        std::size_t writeString(const std::string& s) {
            buffer_ += s;
            return s.size();
        }
        void flush() {
            if (!buffer_.empty()) {
                out_ << buffer_;
                buffer_.clear();
            }
        }
      private:
        std::ostream& out_;
        std::string buffer_;
    };
    {
        BufferedWriter w(f);
        w.writeString("buffered\n");
        std::printf("wrote %d bytes\n", 9);
        w.flush();
    }

    f.close();
    std::error_code ec;
    fs::remove(tmp / "dat1", ec);
    fs::remove(tmp / "dat2", ec);
}
