// A common requirement in programs is getting the number of seconds or
// milliseconds since the Unix epoch (`1970-01-01 00:00:00 UTC`). C++17 pairs
// `<chrono>` duration math with `<ctime>` (`std::gmtime`, `std::strftime`) for
// calendar formatting (C++20 adds `std::chrono::format` and `zoned_time`).
#include <chrono>
#include <ctime>
#include <iostream>
#include <string>

using namespace std::chrono;

std::string formatUnix(long long secs) {
    std::time_t t = static_cast<std::time_t>(secs);
    std::tm* utc = std::gmtime(&t);
    char buf[64];
    std::strftime(buf, sizeof buf, "%a %b %e %T %Y", utc);
    return buf;
}

int main() {
    // Divide `system_clock::now().time_since_epoch()` down to seconds or
    // milliseconds using `duration_cast`.
    auto now = system_clock::now().time_since_epoch();
    std::cout << duration_cast<seconds>(now).count() << std::endl;

    // Convert integer seconds since the epoch into formatted UTC timestamps,
    // analogous to `time.Unix(secs, 0).UTC()`.
    std::cout << formatUnix(0) << std::endl;
    std::cout << formatUnix(1) << std::endl;
    std::cout << formatUnix(1000000000) << std::endl;

    std::cout << duration_cast<milliseconds>(now).count() << std::endl;
}
