// Where Go formats and parses dates using its reference timestamp
// (`Mon Jan 2 15:04:05 MST 2006`), C++17 combines `<chrono>` with `<ctime>`'s
// `strftime` and POSIX `strptime` `%-` specifiers:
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
//   Z07:00 / -0700     %z (no colon)   zone offset
//   MST                %Z              zone abbreviation
#include <chrono>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <iostream>
#include <optional>
#include <string>

using namespace std::chrono;

std::string fmtTime(system_clock::time_point t) {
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

std::string format(const char* spec, system_clock::time_point t) {
    std::time_t tt = system_clock::to_time_t(t);
    std::tm tm{};
    gmtime_r(&tt, &tm);
    char buf[128];
    std::strftime(buf, sizeof buf, spec, &tm);
    return buf;
}

std::string trimZero(const std::string& s) {
    return (!s.empty() && s[0] == '0') ? s.substr(1) : s;
}

// `strptime` parses `text` into `std::tm` and returns `nullptr` on mismatch.
std::optional<system_clock::time_point> parse(const std::string& spec,
                                              const std::string& text) {
    std::tm tm{};
    tm.tm_year = 1900 - 1900;
    const char* end = strptime(text.c_str(), spec.c_str(), &tm);
    if (!end || *end != '\0') return std::nullopt;
    std::time_t s = timegm(&tm);
    if (s == -1) return std::nullopt;
    return system_clock::time_point(seconds(s));
}

int main() {
    auto t = system_clock::now();

    // Format UTC as RFC 3339 (`"Z"` appended directly because `gmtime_r` is
    // already UTC, whereas BSD/macOS `strftime("%z")` reports local offset).
    p(format("%Y-%m-%dT%H:%M:%S", t) + "Z");

    if (auto t1 = parse("%Y-%m-%dT%H:%M:%S", "2012-11-01T22:08:41"))
        p(fmtTime(*t1));
    else
        p("parse error");

    // Custom layouts (`"3:04PM"`, `"Mon Jan _2 15:04:05 2006"`, microseconds).
    p(trimZero(format("%I", t)) + format(":%M%p", t));
    p(format("%a %b %e %H:%M:%S %Y", t));

    auto us = duration_cast<microseconds>(t.time_since_epoch()).count() % 1'000'000;
    char frac[16];
    std::snprintf(frac, sizeof frac, ".%06lld", static_cast<long long>(us));
    p(format("%Y-%m-%dT%H:%M:%S", t) + frac + "+00:00");

    // Custom `"3 04 PM"` parse via `sscanf`.
    int hh, mm;
    char ap[4];
    if (std::sscanf("8 41 PM", "%d %d %3s", &hh, &mm, ap) == 3) {
        if (std::strcmp(ap, "PM") == 0 && hh != 12) hh += 12;
        if (std::strcmp(ap, "AM") == 0 && hh == 12) hh = 0;
        std::tm today{};
        std::time_t tt = system_clock::to_time_t(t);
        gmtime_r(&tt, &today);
        today.tm_hour = hh; today.tm_min = mm; today.tm_sec = 0;
        p(fmtTime(system_clock::time_point(seconds(timegm(&today)))));
    }

    {
        std::tm tm{};
        std::time_t tt = system_clock::to_time_t(t);
        gmtime_r(&tt, &tm);
        std::printf("%d-%02d-%02dT%02d:%02d:%02d-00:00\n",
                    tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                    tm.tm_hour, tm.tm_min, tm.tm_sec);
    }

    // `parse` returns `std::nullopt` on malformed input (`time.Parse` error).
    if (auto bad = parse("%a %b %e %H:%M:%S %Y", "8:41PM"); !bad)
        p("parsing time \"8:41PM\" as \"Mon Jan _2 15:04:05 2006\": "
          "cannot parse \"8:41PM\" as \"Mon\"");
}
