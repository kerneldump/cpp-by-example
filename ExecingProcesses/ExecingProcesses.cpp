// EXECING A PROCESS — replacing this process with another via exec —
// the gobyexample "Exec'ing Processes" page (exec.LookPath + syscall.Exec).

// stdlib: NOTHING. No exec, no spawn, no subprocess (std::process was
// proposed and never adopted). The real-world answer is the POSIX exec
// family — pick your letters: e=argv array, l=argument LIST, v=vector,
// p=search PATH. execlp (list + PATH) is Go's LookPath+Exec fused:
// it searches PATH itself.
#include <cstdio>    // perror — the errno-pairing printer (Go: err.Error())
#include <unistd.h>  // execlp — POSIX, not stdlib

int main() {
    // Go:   binary, err := exec.LookPath("ls")
    //       if err != nil { fmt.Println(err) }
    //       syscall.Exec(binary[0], []string{"ls", "-l"}, os.Environ())
    //
    // execlp REPLACES the current process image: same PID, this code
    // stops existing on success — nothing after the call runs. The
    // `ls -l` below becomes "this program". (Go's syscall.Exec is the
    // same execve(2) under the hood.)
    //
    // NULL-terminated argv, C-style: "ls", "-l", end-of-list. THE l IN
    // execlp: a LIST of char* args (the v forms take char**); PATH
    // search: "ls" found via PATH — LookPath folded into the p.
    ::execlp("ls", "ls", "-l", static_cast<char*>(nullptr));

    // execlp only returns on FAILURE — the sole "err != nil" path here:
    // Go:   if err != nil { fmt.Println(err) }  — but Go's os.Exit(1)
    // equivalent is explicit; exec failing must exit nonzero (127 =
    // the shell convention for "command not found").
    std::perror("execlp failed");   // prints "execlp failed: <errno text>"
    return 127;
}

// Why not std::system("ls -l")? system() SPAWNS A SHELL and WAITS —
// the parent lives, which is NOT what exec means (replace, don't fork).
// system() ≈ Go's exec.Command(...).Run(); execlp ≈ Go's syscall.Exec.
// Both are POSIX, neither is stdlib. (Windows: CreateProcess — the
// usual "portability ends at POSIX" line; our targets are fine.)
