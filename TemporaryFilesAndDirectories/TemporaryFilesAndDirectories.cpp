// TEMPORARY FILES AND DIRECTORIES — the gobyexample "Temporary Files and
// Directories" page: os.CreateTemp("", "sample"), write 4 bytes,
// os.MkdirTemp, filepath.Join + os.WriteFile inside it, deferred cleanup.

// C++17 has pieces (filesystem::temp_directory_path, unique_path was
// PROPOSED then REMOVED from the standard!) — so the port falls back to
// the same POSIX calls Go wraps: mkstemp/mkdtemp. The cleanup half is
// std::filesystem (remove/remove_all), which Go's os package simply
// lacks (os.RemoveAll exists in Go too — this is one of the rare
// "parity" items; the C++ version is the same idea with error codes
// instead of panics).
#include <unistd.h>       // mkstemp, mkdtemp, write, close, unlink

#include <cstdio>         // perror
#include <filesystem>     // temp_directory_path, remove_all, path operator/
#include <fstream>        // the WriteFile port
#include <iostream>
#include <string>

namespace fs = std::filesystem;

int main() {
    // ---- os.CreateTemp("", "sample") — temp FILE ----
    // C++17 had fs::temp_directory_path()/unique_path() in the TS, but
    // unique_path was deleted (races: predict-the-name isn't secure).
    // The portable answer is still mkstemp — same O_EXCL|O_CREAT Go uses:
    char tpl[] = "/tmp/sampleXXXXXX";              // template: X's get randomized
    int fd = ::mkstemp(tpl);                       // creates + opens, 0600
    if (fd < 0) { std::perror("mkstemp"); return 1; }
    std::string fname = tpl;
    std::cout << "Temp file name: " << fname << std::endl;
    const char data[] = {1, 2, 3, 4};              // f.Write([]byte{1,2,3,4})
    if (::write(fd, data, 4) != 4) {
        std::perror("write");
        ::close(fd);
        ::unlink(fname.c_str());
        return 1;
    }
    ::close(fd);                                   // f.Close()
    // defer os.Remove(f.Name()) → manual at scope end (RAII wrapper is
    // production; the Defer topic's ScopeGuard works here too):

    // ---- os.MkdirTemp("", "sampledir") — temp DIRECTORY ----
    char dtpl[] = "/tmp/sampledirXXXXXX";
    if (!::mkdtemp(dtpl)) { std::perror("mkdtemp"); ::unlink(fname.c_str()); return 1; }
    std::string dname = dtpl;
    std::cout << "Temp dir name: " << dname << std::endl;
    // defer os.RemoveAll(dname) → fs::remove_all below — note it RECURSES
    // (Go's os.RemoveAll too; plain remove/unlink does NOT — the pair
    //  remove/remove_all mirrors Go's Remove/RemoveAll 1:1):

    // ---- filepath.Join(dname, "file1") + os.WriteFile ----
    fs::path fname2 = fs::path(dname) / "file1";   // operator/ == filepath.Join
    std::ofstream out(fname2, std::ios::binary);   // WriteFile port: binary
    const char d2[] = {1, 2};                      //  mode disables newline
    out.write(d2, 2);                              //  translation; permissions
    out.close();                                   //  come from umask (or
                                                   //  fs::permissions after)
    std::cout << "Wrote " << fs::file_size(fname2)
              << " bytes to " << fname2 << std::endl;

    // ---- the deferred cleanups, run in order ----
    ::unlink(fname.c_str());                       // os.Remove(file)
    std::error_code ec;                            // remove_all(ec) = the
    fs::remove_all(dname, ec);                     //  non-throwing overload
    if (ec) { std::cerr << "cleanup: " << ec.message() << std::endl; return 1; }
    std::cout << "cleaned up both" << std::endl;

    // std::filesystem's honest scorecard vs Go's os (from FilePaths too):
    //   temp_directory_path     ✓  (os.TempDir)
    //   unique temp name        ✗  — REMOVED from C++17; mkstemp wins
    //   operator/ (Join)        ✓  (filepath.Join)
    //   WriteFile               ~  ofstream, 3 lines not 1
    //   RemoveAll               ✓  fs::remove_all (returns count removed!)
    // C++'s temp-file story is the clearest example yet of the
    // stdlib-vs-os-package gap: Go's os IS a portable syscall wrapper;
    // C++17's filesystem covers paths, removal, and chmod
    // (fs::permissions), but left create-temp and chown to POSIX.
}
