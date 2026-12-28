// SPAWNING PROCESSES — the gobyexample "Spawning Processes" page:
// exec.Command("date").Output(), the *exec.Error vs *exec.ExitError
// split (errors.As), grep with StdinPipe/StdoutPipe + Start/Wait, and
// `bash -c "ls -a -l -h"`.

// C++ stdlib has NO subprocess (C++20 p2510 has been in review since
// 2022 — still absent). The real port is the POSIX layer Go's os/exec
// wraps: pipe + fork + dup2 + execvp + waitpid. ~40 lines you should
// recognize: you've read their man pages. Boost.Process / fmt-free
// libs exist for production; learning the syscalls first is the Go-
// programmer shortcut (you already know what exec.Cmd does — now see
// what it DOES).
#include <array>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

namespace {

struct Result {
    std::string output;       // captured stdout
    int exitCode = -1;        // WEXITSTATUS (Go's *exec.ExitError)
    bool execFailed = false;  // binary never ran (Go's *exec.Error)
};

// Go:   exec.Command("date").Output()  — run to completion, capture
// stdout. The syscall choreography, uncommented once so it can be read
// as a unit:
Result run(const std::vector<std::string>& argv) {
    int outfd[2];
    if (::pipe(outfd) != 0) { std::perror("pipe"); std::exit(1); }

    pid_t pid = ::fork();                            // Go: os.StartProcess
    if (pid < 0) { std::perror("fork"); std::exit(1); }
    if (pid == 0) {                                  // ---- child ----
        ::dup2(outfd[1], STDOUT_FILENO);             // StdoutPipe wiring:
        ::close(outfd[0]); ::close(outfd[1]);        //   fd 1 -> our read end
        std::vector<char*> cargv;                    // exec.Command builds
        for (auto& a : argv) cargv.push_back(const_cast<char*>(a.c_str()));
        cargv.push_back(nullptr);                    //   this nullptr list
        ::execvp(cargv[0], cargv.data());            // PATH lookup, like
        std::_Exit(127);                             //   "command not found"
    }                                                //   (sh's 127 convention)
    // ---- parent ----
    ::close(outfd[1]);
    Result r;
    std::array<char, 4096> buf;
    ssize_t n;
    while ((n = ::read(outfd[0], buf.data(), buf.size())) > 0)   // Output()
        r.output.append(buf.data(), static_cast<size_t>(n));     //   reads all
    ::close(outfd[0]);
    int status = 0;
    ::waitpid(pid, &status, 0);                      // Go: Wait()
    if (WIFEXITED(status)) {
        r.exitCode = WEXITSTATUS(status);            // Go's ExitError.ExitCode()
        r.execFailed = (r.exitCode == 127);          // our *exec.Error marker
    }
    return r;
}

// The Go errors.As cascade, printed in the page's exact words:
void reportErrors(const std::string& label, const Result& r) {
    if (r.execFailed)
        std::cout << "failed executing: exec: \"" << label
                  << "\": executable file not found in $PATH" << std::endl;
    else if (r.exitCode != 0)
        std::cout << "command exit rc = " << r.exitCode << std::endl;
}

}  // namespace

int main() {
    // ---- Go:   dateCmd := exec.Command("date"); dateOut, err := Output()
    Result date = run({"date"});
    if (date.execFailed || date.exitCode != 0) { /* Go: panic(err) */ }
    std::cout << "> date" << std::endl;
    std::cout << date.output;                        // date's own \n ends it

    // ---- Go:   exec.Command("date", "-x").Output() → *exec.ExitError
    // (date exists, RUNS, and exits non-zero — GNU date: "invalid date",
    //  rc=1. The ERROR TYPE you get distinguishes "broken binary" from
    //  "binary that failed", and the port keeps that with the 127 trick:)
    Result badDate = run({"date", "-x"});
    reportErrors("date", badDate);                   // command exit rc = 1

    // ---- Go:   *exec.Error — the command itself isn't found.
    Result missing = run({"this-command-does-not-exist"});
    reportErrors("this-command-does-not-exist", missing);
    // (Go distinguishes the two error TYPES structurally — exec.Cmd
    //  knows Start failed. Our child encodes that as 127; production
    //  ports use waitpid's status more carefully or Boost.Process, which
    //  returns std::error_code like Go returns error.)

    // ---- Go:   grepCmd := exec.Command("grep", "hello")
    //            grepIn, _ := grepCmd.StdinPipe(); grepOut, _ := StdoutPipe()
    //            grepCmd.Start(); grepIn.Write(...); grepIn.Close()
    //            grepBytes, _ := io.ReadAll(grepOut); grepCmd.Wait()
    int in[2], out[2];
    ::pipe(in);   // StdinPipe: parent writes -> child's fd 0
    ::pipe(out);  // StdoutPipe: child's fd 1 -> parent reads
    pid_t pid = ::fork();
    if (pid == 0) {
        ::dup2(in[0], STDIN_FILENO);
        ::dup2(out[1], STDOUT_FILENO);
        ::close(in[0]); ::close(in[1]); ::close(out[0]); ::close(out[1]);
        ::execlp("grep", "grep", "hello", static_cast<char*>(nullptr));
        std::_Exit(127);
    }
    ::close(in[0]); ::close(out[1]);
    ::write(in[1], "hello grep\ngoodbye grep", 22);  // grepIn.Write(...)
    ::close(in[1]);                                  // grepIn.Close() —
    std::string grepBytes;                           // WITHOUT THIS CLOSE
    std::array<char, 4096> buf;                      // grep waits for EOF
    ssize_t n;                                       // forever: Go's example
    while ((n = ::read(out[0], buf.data(), buf.size())) > 0)
        grepBytes.append(buf.data(), static_cast<size_t>(n));
    ::close(out[0]);
    int status = 0;
    ::waitpid(pid, &status, 0);                      // grepCmd.Wait()
    (void)status;
    std::cout << "> grep hello" << std::endl;
    std::cout << grepBytes;                          // "hello grep\n"
    // The Close-after-Write lesson is IDENTICAL in Go and C++: a pipe
    // with no EOF leaves the reader blocked. Go's StdinPipe.Close() and
    // our close() are the same call; forgetting it hangs both.

    // ---- Go:   exec.Command("bash", "-c", "ls -a -l -h")
    Result ls = run({"bash", "-c", "ls -a -l -h"});
    std::cout << "> ls -a -l -h" << std::endl;
    std::cout << ls.output;
    // (Same helper, argv built like exec.Command. NOTE: execvp does NO
    //  shell quoting — like Go, "ls -a -l -h" as ONE argument would be a
    //  "file not found", which is why bash -c is the shell-string escape
    //  hatch in both languages. Also like Go: argv[0] is convention.)

    // What Go's exec.Command adds that this port skips (all real):
    //   Env/Dir    → third execve arg / fchdir before exec
    //   CombinedOutput → dup2(outfd[1], STDERR_FILENO) too
    //   context timeout → waitpid + timer (or POSIX timers + pthread_kill)
    //   Setuid/credentials → the posix_spawn modern path: posix_spawnp
    //   (fork-less, what Go itself prefers on Linux via clone()).
    // When to stop hand-rolling: any of the above beyond one line →
    // Boost.Process (boost.org, header+lib dep) — same story as always:
    // stdlib stops where syscalls begin.
}
