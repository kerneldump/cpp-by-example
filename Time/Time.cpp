// C++17's `<chrono>` provides type-safe clocks and durations, while calendar
// breakdown (`year`, `month`, `weekday`) relies on `<ctime>` until C++20's
// calendar extensions.
#include <chrono>
#include <cstdio>
#include <ctime>
#include <iostream>
#include <string>

using namespace std::chrono;

// Format a `time_point` in UTC with nanosecond precision. Accepting a
// `nanoseconds` `time_point` works uniformly across platforms whose
// `system_clock` ticks in microseconds (macOS) or nanoseconds (Linux).
std::string fmtTime(time_point<system_clock, nanoseconds> t) {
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

int main() {
    auto now = system_clock::now();
    p(fmtTime(now));

    // Construct a specific UTC timestamp (`time.Date`) via `std::tm` (note
    // `tm_year` is years since 1900 and `tm_mon` is 0-indexed) plus `timegm`.
    std::tm thenTm{};
    thenTm.tm_year = 2009 - 1900;
    thenTm.tm_mon  = 11 - 1;
    thenTm.tm_mday = 17; thenTm.tm_hour = 20;
    thenTm.tm_min  = 34; thenTm.tm_sec  = 58;
    std::time_t thenSecs = timegm(&thenTm);
    auto then = system_clock::time_point(seconds(thenSecs))
                + nanoseconds(651387237);
    p(fmtTime(then));

    // Extract calendar components via `gmtime_r`, corresponding to `Year()`,
    // `Month()`, `Day()`, `Hour()`, `Minute()`, `Second()`, and `Weekday()`.
    std::tm t{};
    gmtime_r(&thenSecs, &t);
    p(t.tm_year + 1900);
    static const char* months[] = {"January","February","March","April",
        "May","June","July","August","September","October","November","December"};
    p(months[t.tm_mon]);
    p(t.tm_mday);
    p(t.tm_hour);
    p(t.tm_min);
    p(t.tm_sec);
    auto thenNs = (duration_cast<nanoseconds>(then.time_since_epoch()).count()
                   % 1'000'000'000);
    p(thenNs);
    p("UTC");
    static const char* days[] = {"Sunday","Monday","Tuesday","Wednesday",
                                 "Thursday","Friday","Saturday"};
    p(days[t.tm_wday]);

    // `time_point` relational operators match `Before`, `After`, and `Equal`.
    std::cout << std::boolalpha;
    p(then < now);
    p(then > now);
    p(then == now);

    // Subtracting two `time_point`s yields a `duration` (`now.Sub(then)`), and
    // `+` / `-` shift timestamps forward or backward (`then.Add(±diff)`).
    auto diff = now - then;
    auto diffNs = duration_cast<nanoseconds>(diff).count();
    std::printf("%lldh%lldm%llds\n",
        static_cast<long long>(diffNs / 3'600'000'000'000),
        static_cast<long long>(diffNs % 3'600'000'000'000 / 60'000'000'000),
        static_cast<long long>(diffNs % 60'000'000'000 / 1'000'000'000));
    std::printf("%.17g\n", diffNs / 3'600'000'000'000.0);
    std::printf("%.17g\n", diffNs / 60'000'000'000.0);
    std::printf("%.17g\n", diffNs / 1'000'000'000.0);
    p(diffNs);

    p(fmtTime(then + diff));
    p(fmtTime(then - diff));
}
