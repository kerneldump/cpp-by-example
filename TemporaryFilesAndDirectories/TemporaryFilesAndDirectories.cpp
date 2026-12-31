// C++17 `<filesystem>` handles path joins and recursive cleanup (`remove_all`),
// while race-free temporary file and directory creation (`mkstemp`, `mkdtemp`)
// comes from POSIX `<unistd.h>`.
#include <unistd.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

int main() {
    // `mkstemp` atomically creates and opens a unique file with mode `0600`,
    // analogous to `os.CreateTemp("", "sample")`.
    char tpl[] = "/tmp/sampleXXXXXX";
    int fd = ::mkstemp(tpl);
    if (fd < 0) { std::perror("mkstemp"); return 1; }
    std::string fname = tpl;
    std::cout << "Temp file name: " << fname << std::endl;

    const char data[] = {1, 2, 3, 4};
    if (::write(fd, data, 4) != 4) {
        std::perror("write");
        ::close(fd);
        ::unlink(fname.c_str());
        return 1;
    }
    ::close(fd);

    // `mkdtemp` creates a unique temporary directory (`os.MkdirTemp`).
    char dtpl[] = "/tmp/sampledirXXXXXX";
    if (!::mkdtemp(dtpl)) {
        std::perror("mkdtemp");
        ::unlink(fname.c_str());
        return 1;
    }
    std::string dname = dtpl;
    std::cout << "Temp dir name: " << dname << std::endl;

    // Write a file inside the temporary directory (`std::ios::binary` disables
    // text newline translation; permissions follow `umask` or `fs::permissions`).
    fs::path fname2 = fs::path(dname) / "file1";
    std::ofstream out(fname2, std::ios::binary);
    const char d2[] = {1, 2};
    out.write(d2, 2);
    out.close();
    std::cout << "Wrote " << fs::file_size(fname2)
              << " bytes to " << fname2 << std::endl;

    // Clean up both temporary artifacts (`os.Remove` and `os.RemoveAll`).
    ::unlink(fname.c_str());
    std::error_code ec;
    fs::remove_all(dname, ec);
    if (ec) { std::cerr << "cleanup: " << ec.message() << std::endl; return 1; }
    std::cout << "cleaned up both" << std::endl;
}
