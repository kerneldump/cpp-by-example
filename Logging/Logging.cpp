// Go's standard library includes `log` for timestamped diagnostics and
// `log/slog` for structured output. C++ has no standard logging library
// (projects typically use `spdlog`), so this example builds a small
// stream-backed `Logger` with the same building blocks: a mutex, a timestamp,
// a prefix, and an `std::ostream` sink.
#include <chrono>
#include <cstdio>
#include <ctime>
#include <iostream>
#include <mutex>
#include <ostream>
#include <sstream>
#include <string>

// One process-wide mutex serializes every logger write. Unlike Go's `log`,
// which formats a buffer and issues one atomic `Write`, C++ `<<` chains run
// multiple stream operations that could interleave across logger instances.
std::mutex gLogMutex;

class Logger {
public:
    Logger(std::ostream& out, std::string prefix, bool stampTime, bool stampMicro)
        : out_(out), prefix_(std::move(prefix)), time_(stampTime), micro_(stampMicro) {}

    void println(const std::string& msg) {
        std::lock_guard<std::mutex> lock(gLogMutex);
        std::string line = prefix_;
        if (time_) {
            auto now = std::chrono::system_clock::now();
            std::time_t t = std::chrono::system_clock::to_time_t(now);
            std::tm tmv{};
            // Use POSIX `localtime_r` rather than `std::localtime`, which
            // returns a shared static buffer that races across threads.
            if (!localtime_r(&t, &tmv)) { out_ << line << msg << std::endl; return; }
            char buf[32];
            std::strftime(buf, sizeof buf, "%Y/%m/%d %H:%M:%S", &tmv);
            line += buf;
            if (micro_) {
                auto us = std::chrono::duration_cast<std::chrono::microseconds>(
                              now.time_since_epoch()).count() % 1000000;
                char frac[16];
                std::snprintf(frac, sizeof frac, ".%06d", static_cast<int>(us));
                line += frac;
            }
            line += " ";
        }
        out_ << line << msg << std::endl;
    }

    void setPrefix(std::string p) {
        std::lock_guard<std::mutex> lock(gLogMutex);
        prefix_ = std::move(p);
    }

private:
    std::ostream& out_;
    std::string prefix_;
    bool time_, micro_;
};

int main() {
    // A default logger writes timestamped lines to `std::cerr`, matching
    // Go's `log.Println` and `log.Lmicroseconds`.
    Logger standard(std::cerr, "", true, false);
    standard.println("standard logger");

    Logger micro(std::cerr, "", true, true);
    micro.println("with micro");

    // Passing `std::cout` and a prefix mirrors `log.New(os.Stdout, "my:", ...)`,
    // and `setPrefix` updates the prefix dynamically.
    Logger mylog(std::cout, "my:", true, false);
    mylog.println("from mylog");

    mylog.setPrefix("ohmy:");
    mylog.println("from mylog");

    // Because `Logger` accepts any `std::ostream&`, logging into an
    // `std::ostringstream` works just like `log.New(&buf, ...)` with `bytes.Buffer`.
    std::ostringstream buf;
    Logger buflog(buf, "buf:", true, false);
    buflog.println("hello");
    std::cout << "from buflog:" << buf.str();

    // For structured JSON logging (`log/slog`), format UTC timestamps with
    // `gmtime_r` and emit key-value fields alongside the message.
    auto slogLine = [](const std::string& level, const std::string& msg,
                       const std::string& fields) {
        auto now = std::chrono::system_clock::now();
        std::time_t t = std::chrono::system_clock::to_time_t(now);
        std::tm tmv{};
        if (!gmtime_r(&t, &tmv))
            return;
        char ts[32];
        std::strftime(ts, sizeof ts, "%Y-%m-%dT%H:%M:%SZ", &tmv);
        std::cerr << "{\"time\":\"" << ts << "\",\"level\":\"" << level
                  << "\",\"msg\":\"" << msg << "\"" << fields << "}" << std::endl;
    };
    slogLine("INFO", "hi there", "");
    slogLine("INFO", "hello again", R"(,"key":"val","age":25)");
}
