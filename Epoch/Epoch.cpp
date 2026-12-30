// The Unix EPOCH — seconds since 1970-01-01 UTC — and pretty-printing
// dates: the gobyexample "Epoch" page.

// Go's time package is one stdlib win C++ has never matched: chrono is
// powerful but C-style time_t is its weak half. Note what's stdlib vs
// C-inherited vs missing:
//   Go time.Now().Unix()      → std::chrono (stdlib)
//   Go time.Unix(...).Format  → std::gmtime + std::strftime — ISO
//                                standard <ctime>, the C half of the
//                                stdlib (NOT POSIX-only; localtime_r
//                                and friends ARE the POSIX additions)
//   Go time.Format layouts    → std::format("{:%Y-%m-%d}", t) — the
//                                C++20 chrono format spec (not C++17)
#include <chrono>
#include <ctime>
#include <iostream>
#include <string>

using namespace std::chrono;

// Go:   time.Unix(n, 0).UTC().Format("Mon Jan _2 15:04:05 2006")
// strftime's %a %b %e %T %Y is the same layout — but the layout
// STRINGS differ in philosophy: Go spells the reference time
// "Mon Jan 2 15:04:05 MST 2006" (a memorable time value); C uses %
// escapes inherited from the 1980s.
std::string formatUnix(long long secs) {
    std::time_t t = static_cast<std::time_t>(secs);
    std::tm* utc = std::gmtime(&t);        // gmtime: UTC (localtime: your tz)
    char buf[64];
    std::strftime(buf, sizeof buf, "%a %b %e %T %Y", utc);  // "Mon Jan _2 ..."
    return buf;
}

int main() {
    // Go:   fmt.Println(time.Now().Unix())
    // chrono's epoch is duration arithmetic, not a method call:
    // now() - epoch, divided down to seconds. No time.Time type exists;
    // it's a time_point on a clock.
    auto now = system_clock::now().time_since_epoch();
    std::cout << duration_cast<seconds>(now).count() << std::endl;

    // Go:   time.Unix(0, 0)  /  time.Unix(1, 0)  /  time.Unix(1e9, 0)
    std::cout << formatUnix(0)   << std::endl;   // Thu Jan  1 00:00:00 1970
    std::cout << formatUnix(1)   << std::endl;   // Thu Jan  1 00:00:01 1970
    std::cout << formatUnix(1000000000) << std::endl;  // Sun Sep  9 01:46:40 2001
    // (Go prints the same instant for 1e9 — the epoch is a shared truth.)

    // Go:   time.Now().UnixMilli()
    std::cout << duration_cast<milliseconds>(now).count() << std::endl;

    // The gap to remember: Go's time.Time carries a *location* (tz) with
    // every value; C++ (until C++20's zoned_time) has none — gmtime vs
    // localtime is your whole tz story, exactly like Go's .UTC()/.Local().
}
