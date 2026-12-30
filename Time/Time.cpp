// TIME — the gobyexample "Time" page: time.Now, time.Date, all the
// accessors (Year/Month/…/Weekday/Location), Before/After/Equal,
// Sub → Duration's Hours/Minutes/Seconds/Nanoseconds, Add(±diff).

// C++17's <chrono> has DURATIONS and CLOCK READS but NO calendar type:
// no year(), no Month(), no weekday, no timezone. Everything below is
// the C-time API (time_t/tm/gmtime) that <chrono> never replaced —
// the hole Go's time.Time fills natively. C++20's <chrono> is the real
// answer (sys_days, month_day, zoned_time — a calendar library that
// shipped 8 years after Go's time.Time); this file is what you write
// when stuck at C++17:
#include <chrono>
#include <cstdio>
#include <ctime>
#include <iostream>
#include <string>

using namespace std::chrono;

// Go's fmt.Println(t) → "2026-07-28 12:34:56.789 +0000 UTC m=+0.001".
// time_point prints as an opaque count in C++ (operator<< exists for
// durations, NOT for time_points pre-C++20) — so: format by hand.
// The parameter is NANOSECOND-qualified, not system_clock::time_point:
// macOS libc++ makes system_clock TICK IN MICROSECONDS (libstdc++ uses
// nanoseconds), and a time_point<system_clock, nanoseconds> — which is
// what `then + nanoseconds(…)` below yields — will NOT implicitly
// narrow back to microseconds. Widening is implicit, narrowing is not:
// take the WIDE type and both platforms flow.
std::string fmtTime(time_point<system_clock, nanoseconds> t) {
    auto ns = duration_cast<nanoseconds>(t.time_since_epoch());
    auto secs = duration_cast<seconds>(ns);
    std::time_t tt = static_cast<std::time_t>(secs.count());
    std::tm tm{};
    gmtime_r(&tt, &tm);                            // localtime_r for local
    char buf[64];
    std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tm);
    char out[128];
    std::snprintf(out, sizeof out, "%s.%09lld +0000 UTC", buf,
                  static_cast<long long>((ns - secs).count()));  // DURATION
                 //  subtraction THEN count — subtracting the raw counts
                 //  (1.7e18 - 1.7e9) would print garbage; the units live
                 //  in the TYPE, and ignoring that is chrono bug #1
    return out;
}
// p := fmt.Println (the page's alias):
template <class T> void p(const T& v) { std::cout << v << std::endl; }

int main() {
    auto now = system_clock::now();                // now := time.Now()
    p(fmtTime(now));

    // Go:   time.Date(2009, 11, 17, 20, 34, 58, 651387237, time.UTC)
    // tm's absurd 1900/0 offsets are the first culture shock:
    std::tm thenTm{};
    thenTm.tm_year = 2009 - 1900;                  // years since 1900 (!)
    thenTm.tm_mon  = 11 - 1;                       // 0-11 (!)
    thenTm.tm_mday = 17; thenTm.tm_hour = 20;
    thenTm.tm_min  = 34; thenTm.tm_sec  = 58;
    std::time_t thenSecs = timegm(&thenTm);        // UTC mktime (BSD/glibc/
    auto then = system_clock::time_point(seconds(thenSecs))  // POSIX.1-2024;
                + nanoseconds(651387237);          //  C++20 sys_days avoids it)
    p(fmtTime(then));

    // ---- the accessors Go HAS and C++17 lacks (all 8 of them) ----
    std::tm t{};
    gmtime_r(&thenSecs, &t);
    p(t.tm_year + 1900);                           // p(then.Year())
    static const char* months[] = {"January","February","March","April",
        "May","June","July","August","September","October","November","December"};
    p(months[t.tm_mon]);                           // p(then.Month()) — Go: a
    p(t.tm_mday);                                  //  time.Month VALUE; here
    p(t.tm_hour);                                  //  a NAME (Go prints the
    p(t.tm_min);                                //  name because Month has
    p(t.tm_sec);                                //  a String() method)
    auto thenNs = (duration_cast<nanoseconds>(then.time_since_epoch()).count()
                   % 1'000'000'000);
    p(thenNs);                                     // p(then.Nanosecond())
    p("UTC");                                      // p(then.Location()) —
    static const char* days[] = {"Sunday","Monday","Tuesday","Wednesday",
                                 "Thursday","Friday","Saturday"};
    p(days[t.tm_wday]);                            // p(then.Weekday())
    // (Location/Weekday's existence in Go is a design statement: a
    //  time.Time without a zone is ill-defined; C++ time_t is naive-until-
    //  you-decode, which is where half of production timezone bugs live.)

    // ---- comparisons (Go's before/after/equal — one real trap) ----
    std::cout << std::boolalpha;
    p(then < now);                                 // then.Before(now)
    p(then > now);                                 // then.After(now)
    p(then == now);                                // then.Equal(now) —
                                                   //  time_point compares
                                                   //  EXACTLY (ns); Go's
                                                   //  Equal does too, and
                                                   //  == compares the WALL
                                                   //  (monotonic clock too)

    // ---- Sub → Duration ----
    auto diff = now - then;                        // diff := now.Sub(then)
    auto diffNs = duration_cast<nanoseconds>(diff).count();  // duration in ns
    std::printf("%lldh%lldm%llds\n",               // Go's Duration String is
        static_cast<long long>(diffNs / 3'600'000'000'000),        // "36h4m5.5s";
        static_cast<long long>(diffNs % 3'600'000'000'000          //  hand-built
                               / 60'000'000'000),
        static_cast<long long>(diffNs % 60'000'000'000 / 1'000'000'000));
    std::printf("%.17g\n", diffNs / 3'600'000'000'000.0);   // diff.Hours()
    std::printf("%.17g\n", diffNs / 60'000'000'000.0);      // diff.Minutes()
    std::printf("%.17g\n", diffNs / 1'000'000'000.0);       // diff.Seconds()
    p(diffNs);                                     // diff.Nanoseconds() — int64
                                                   //  (Go's Duration IS int64
                                                   //  ns; 292-year overflow
                                                   //  BOTH languages share)

    // ---- Add(±diff) — Go: then.Add(diff), then.Add(-diff) ----
    p(fmtTime(then + diff));                       // == now, to the ns
    p(fmtTime(then - diff));                       // 2009 minus 16 years ≈
                                                   //  1993 (Go: same)

    // Honest ledger vs Go's time package (this is the WORST stdlib gap
    // so far — table of what C++17 simply does not have):
    //   calendar type (year/month/day arithmetic)  ✗ — C-time tm, 1900/0
    //   timezone support                           ✗ — gmtime/localtime only
    //   parsing/formatting                          ✗ — strftime yes, but
    //     time.Format layout                         Go's reference-time
    //     "2006-01-02" trick                         has no C++ analogue
    //   monotonic + wall clock together             ✗ — steady_clock is a
    //     SEPARATE type (Go hides both in ONE time.Time)
    //   Duration.String ("36h4m5s")                  ✗ — above lines
    // C++20's <chrono> closes MOST of this (calendar, formatting with
    // parse/v0 syntax, time_zones via the db) — but that's C++20; when
    // you must stay at 17: Howard Hinnant's date.h (the direct
    // predecessor, single header) is what teams fetch for the same
    // reason Go users fetch nothing.
}
