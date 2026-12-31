// Standard C++ has no process-replacement API; on Unix systems we call POSIX
// `execlp`, which combines Go's `exec.LookPath` (`PATH` search) and
// `syscall.Exec` (replacing the current process image in place).
#include <cstdio>
#include <unistd.h>

int main() {
    // `execlp` takes a null-terminated argument list (`argv[0]` first) and
    // replaces the running process on success, keeping the same PID.
    ::execlp("ls", "ls", "-l", static_cast<char*>(nullptr));

    // `execlp` only returns if execution failed; print `errno` via `perror`
    // and exit with shell status `127`.
    std::perror("execlp failed");
    return 127;
}
