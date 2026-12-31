// C++ has no subprocess API in its standard library, so spawning external
// programs uses POSIX `pipe`, `fork`, `dup2`, `execvp`, and `waitpid`—the same
// syscalls wrapped by Go's `os/exec` (or libraries like Boost.Process).
#include <array>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

namespace {

struct Result {
    std::string output;
    std::string stderrText;
    int exitCode = -1;
    bool execFailed = false;
};

// `run` mirrors `exec.Command(...).Output()`: it captures `stdout` via a pipe
// and parks `stderr` in a temporary file (matching `exec.ExitError.Stderr`
// without risking a two-pipe buffer deadlock).
Result run(const std::vector<std::string>& argv) {
    int outfd[2];
    if (::pipe(outfd) != 0) { std::perror("pipe"); std::exit(1); }

    char errpath[] = "/tmp/cpp-by-example-stderr-XXXXXX";
    int errfd = ::mkstemp(errpath);

    pid_t pid = ::fork();
    if (pid < 0) { std::perror("fork"); std::exit(1); }
    if (pid == 0) {
        ::dup2(outfd[1], STDOUT_FILENO);
        if (errfd >= 0) ::dup2(errfd, STDERR_FILENO);
        ::close(outfd[0]); ::close(outfd[1]);
        if (errfd >= 0) ::close(errfd);
        std::vector<char*> cargv;
        for (auto& a : argv) cargv.push_back(const_cast<char*>(a.c_str()));
        cargv.push_back(nullptr);
        ::execvp(cargv[0], cargv.data());
        std::_Exit(127);
    }

    ::close(outfd[1]);
    Result r;
    std::array<char, 4096> buf;
    ssize_t n;
    while ((n = ::read(outfd[0], buf.data(), buf.size())) > 0)
        r.output.append(buf.data(), static_cast<size_t>(n));
    ::close(outfd[0]);
    int status = 0;
    ::waitpid(pid, &status, 0);
    if (errfd >= 0) {
        ::lseek(errfd, 0, SEEK_SET);
        char ebuf[4096];
        ssize_t en;
        while ((en = ::read(errfd, ebuf, sizeof ebuf)) > 0)
            r.stderrText.append(ebuf, static_cast<size_t>(en));
        ::close(errfd);
        ::unlink(errpath);
    }
    if (WIFEXITED(status)) {
        r.exitCode = WEXITSTATUS(status);
        r.execFailed = (r.exitCode == 127);
    } else if (WIFSIGNALED(status)) {
        r.exitCode = 128 + WTERMSIG(status);
    }
    return r;
}

// Distinguish a missing executable (exit status 127, like `*exec.Error`) from
// a command that ran and exited non-zero (`*exec.ExitError`).
void reportErrors(const std::string& label, const Result& r) {
    if (r.execFailed)
        std::cout << "failed executing: exec: \"" << label
                  << "\": executable file not found in $PATH" << std::endl;
    else if (r.exitCode != 0)
        std::cout << "command exit rc = " << r.exitCode << std::endl;
}

}  // namespace

int main() {
    // Run `date` and print its captured output.
    Result date = run({"date"});
    if (date.execFailed || date.exitCode != 0) { return 1; }
    std::cout << "> date" << std::endl;
    std::cout << date.output;

    // Inspect errors when a flag is invalid (`date -x`) versus when the binary
    // does not exist on `PATH`.
    Result badDate = run({"date", "-x"});
    reportErrors("date", badDate);

    Result missing = run({"this-command-does-not-exist"});
    reportErrors("this-command-does-not-exist", missing);

    // Wire both `stdin` and `stdout` pipes to `grep hello`, matching
    // `StdinPipe` and `StdoutPipe`. Closing `in[1]` after writing sends `EOF`
    // so `grep` finishes reading and exits.
    int in[2], out[2];
    if (::pipe(in) != 0 || ::pipe(out) != 0) {
        std::perror("pipe");
        return 1;
    }
    pid_t pid = ::fork();
    if (pid < 0) {
        std::perror("fork");
        return 1;
    }
    if (pid == 0) {
        if (::dup2(in[0], STDIN_FILENO) < 0 || ::dup2(out[1], STDOUT_FILENO) < 0)
            std::_Exit(126);
        ::close(in[0]); ::close(in[1]); ::close(out[0]); ::close(out[1]);
        ::execlp("grep", "grep", "hello", static_cast<char*>(nullptr));
        std::_Exit(127);
    }
    ::close(in[0]); ::close(out[1]);
    const char grepInput[] = "hello grep\ngoodbye grep";
    if (::write(in[1], grepInput, sizeof(grepInput) - 1) < 0)
        std::perror("write");
    ::close(in[1]);
    std::string grepBytes;
    std::array<char, 4096> buf;
    ssize_t n;
    while ((n = ::read(out[0], buf.data(), buf.size())) > 0)
        grepBytes.append(buf.data(), static_cast<size_t>(n));
    ::close(out[0]);
    int status = 0;
    ::waitpid(pid, &status, 0);
    (void)status;
    std::cout << "> grep hello" << std::endl;
    std::cout << grepBytes;

    // `execvp` passes arguments directly without a shell; invoke `bash -c`
    // explicitly when running a full shell command string.
    Result ls = run({"bash", "-c", "ls -a -l -h"});
    std::cout << "> ls -a -l -h" << std::endl;
    std::cout << ls.output;
}
