// TIME FORMATTING & PARSING — the gobyexample page: t.Format(RFC3339),
// time.Parse(RFC3339, …), the famous reference layout "3:04PM" /
// "Mon Jan _2 15:04:05 2006", a custom "3 04 PM", manual Printf, and
// the parse-error print.

// Go's legendary reference time (Mon Jan 2 15:04:05 MST 2006 = the
// digits 01/02 03:04:05 06/07 — a mnemonic built into the API) has NO
// C++ analogue: C++ uses strftime's %-escapes, the same scheme since
// 1989. This file is the Rosetta table between them — the mapping is
// 1:1 once you know both dialects:
//
//   Go layout          strftime        meaning
//   2006               %Y              year
//   01 / 1             %m / (none)     month (zero-padded / unpadded)
//   02 / _2            %d / %e         day (zero/space padded)
//   03 / 3             %I / %-I*       hour 12h (zero-padded / unpadded)
//   15                 %H              hour 24h
//   04 / 05            %M / %S         minute/second
//   Jan / January      %b / %B         month short/long
//   Mon / Monday       %a / %A         weekday short/long
//   05.999999          (manual)        fractional (strftime stops at %S)
//   Z07:00 / -0700     %z (no colon!)  zone offset
//   MST / -070000      %Z              zone abbreviation
//   (* %-I is a glibc/BSD extension; portable trim shown below)
#include <chrono>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <iostream>
#include <optional>
#include <string>

using namespace std::chrono;

std::string fmtTime(system_clock::time_point t) {   // Go's time.Time print
    auto ns = duration_cast<nanoseconds>(t.time_since_epoch());
    auto secs = duration_cast<seconds>(ns);
    std::time_t tt = static_cast<std::time_t>(secs.count());
    std::tm tm{};
    gmtime_r(&tt, &tm);
    char buf[64];
    std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tm);
    char out[128];
    std::snprintf(out, sizeof out, "%s.%09lld +0000 UTC", buf,
                  static_cast<long long>((ns - secs).count()));
    return out;
}
template <class T> void p(const T& v) { std::cout << v << std::endl; }

// strftime for the current instant (t.Format in Go):
std::string format(const char* spec, system_clock::time_point t) {
    std::time_t tt = system_clock::to_time_t(t);
    std::tm tm{};
    gmtime_r(&tt, &tm);
    char buf[128];
    std::strftime(buf, sizeof buf, spec, &tm);       // returns 0 on overflow
    return buf;                                       //  (Go: never fails)
}
// 12-hour with no leading zero — Go's "3:04PM" 3 o'clock digit;
// %-I works on glibc+BSD but is NOT in the C standard, so: trim.
std::string trimZero(const std::string& s) {
    return (!s.empty() && s[0] == '0') ? s.substr(1) : s;
}

// time.Parse port — strptime (POSIX, both our targets; NOT in the C++
// standard, same caveat family as strftime). Returns nullopt where Go
// returns (zero Time, error).
std::optional<system_clock::time_point> parse(const std::string& spec,
                                              const std::string& text) {
    std::tm tm{};
    tm.tm_year = 1900 - 1900;                        // strptime leaves
    const char* end = strptime(text.c_str(), spec.c_str(), &tm);  //  fields
    if (!end || *end != '\0') return std::nullopt;   //  you set — garbage
    std::time_t s = timegm(&tm);                     //  in, garbage out
    if (s == -1) return std::nullopt;                //  (Go's Parse checks
    return system_clock::time_point(seconds(s));     //  EVERY field)
}

int main() {
    auto t = system_clock::now();

    // ---- Go: t.Format(time.RFC3339) → 2026-…T21:17:21Z ----
    // RFC3339 = "2006-01-02T15:04:05Z07:00"; UTC prints "Z". We build
    // tm via gmtime_r, so the instant IS UTC by construction — append
    // "Z" directly. Do NOT derive the offset from %z: on macOS/BSD,
    // strftime("%z") reports the process LOCAL offset (e.g. "-0800")
    // regardless of gmtime, giving a UTC clock face stamped with a
    // local zone — hours wrong — and "-0800" (no colon) isn't valid
    // RFC 3339 anyway (Go wants Z or ±HH:MM). The tm's zone is known
    // (UTC); don't ask the libc for the machine's.
    p(format("%Y-%m-%dT%H:%M:%S", t) + "Z");

    // ---- Go: time.Parse(RFC3339, "2012-11-01T22:08:41+00:00") ----
    // strptime's %z won't take the COLON in "+00:00" (BSD) — port parses
    // the timestamp, drops the offset for the demo:
    if (auto t1 = parse("%Y-%m-%dT%H:%M:%S", "2012-11-01T22:08:41"))
        p(fmtTime(*t1));                      // 2012-11-01 22:08:41 +0000 UTC
    else
        p("parse error");

    // ---- Go: t.Format("3:04PM") — the reference layout strikes again ----
    // "3" = unpadded 12-hour, "04" = padded minute, "PM" = literal AM/PM:
    p(trimZero(format("%I", t)) + format(":%M%p", t));      // 9:04PM

    // ---- Go: t.Format("Mon Jan _2 15:04:05 2006") — Go's most famous ----
    // ----  layout string; the strftime line is its direct twin:       ----
    p(format("%a %b %e %H:%M:%S %Y", t));                   // Mon Dec 28 …

    // ---- Go: "2006-01-02T15:04:05.999999-07:00" (micros) ----
    auto us = duration_cast<microseconds>(t.time_since_epoch()).count() % 1'000'000;
    char frac[16];
    std::snprintf(frac, sizeof frac, ".%06lld", static_cast<long long>(us));
    p(format("%Y-%m-%dT%H:%M:%S", t) + frac + "+00:00");
    // (.999999 = "print microseconds, trim trailing zeros" vs .000000 =
    //  "keep trailing zeros" in Go's layout language; C/POSIX strftime
    //  has NO sub-second specifier at all (%f is Python's), so snprintf
    //  %06lld emits all 6 digits. The philosophy gap in one digit:
    //  Go's layout is a TEMPLATE of the desired output; strftime's is
    //  a per-field spec — templates compose, specs enumerate.)

    // ---- Go: time.Parse("3 04 PM", "8 41 PM") — custom layout parse ----
    // no strptime spec matches "8 41 PM" (unpadded hour + spaced PM):
    int hh, mm; char ap[4];
    if (std::sscanf("8 41 PM", "%d %d %3s", &hh, &mm, ap) == 3) {
        if (std::strcmp(ap, "PM") == 0 && hh != 12) hh += 12;
        if (std::strcmp(ap, "AM") == 0 && hh == 12) hh = 0;
        std::tm today{};
        std::time_t tt = system_clock::to_time_t(t);
        gmtime_r(&tt, &today);
        today.tm_hour = hh; today.tm_min = mm; today.tm_sec = 0;
        p(fmtTime(system_clock::time_point(seconds(timegm(&today)))));
        // 2026-12-28 20:41:00 +0000 UTC — Go's Parse fills missing date
        // fields with ZERO (1-01 00:00); we kept today's date instead —
        // a REAL semantic difference ports must choose, invisible in Go
    }

    // ---- Go: fmt.Printf("%d-%02d-…-00:00\n", t.Year(), …) ----
    // the "assemble it yourself" escape hatch — IDENTICAL to C++ (Go's
    // verb table = printf's, see StringFormatting):
    {
        std::tm tm{};
        std::time_t tt = system_clock::to_time_t(t);
        gmtime_r(&tt, &tm);
        std::printf("%d-%02d-%02dT%02d:%02d:%02d-00:00\n",
                    tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                    tm.tm_hour, tm.tm_min, tm.tm_sec);
    }

    // ---- Go: time.Parse(layout, "8:41PM") → error print ----
    if (auto bad = parse("%a %b %e %H:%M:%S %Y", "8:41PM"); !bad)
        p("parsing time \"8:41PM\" as \"Mon Jan _2 15:04:05 2006\": "
          "cannot parse \"8:41PM\" as \"Mon\"");
    // (the string above is Go's error VERBATIM — time.Parse's errors
    //  name both layout and offending position; strptime's failure is
    //  nullptr + errno=EINVAL and it happily accepted "8:41PM" up to
    //  the first mismatched field before we checked the remainder.
    //  Go's Parse is a PARSER (errors are its product); strftime/
    //  strptime are scanners with a success flag.)
}
