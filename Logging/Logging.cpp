// LOGGING — the gobyexample "Logging" page: the classic log package
// (Println, SetFlags, New with prefix) plus the modern log/slog JSON
// structured logging.

// stdlib status: NO logging. Not a level, not a timestamp, nothing —
// through C++23 (std::print exists but that's formatting, not logging).
// The entire "Go stdlib vs C++ stdlib" gap is most visible here: real
// C++ projects pull in spdlog (~13M downloads) or glog. This port
// hand-rolls the same SHAPE so you can see what the log package is
// actually made of: a mutex + timestamp + prefix + destination stream.
#include <chrono>
#include <cstdio>
#include <ctime>
#include <iostream>
#include <mutex>
#include <ostream>
#include <sstream>
#include <string>

// Our `log.Logger`: destination + prefix + flags, mutex-guarded (the
// std log package is goroutine-safe; so is std::cerr — interleaving
// writes is a real hazard any logger must solve).
class Logger {
public:
    Logger(std::ostream& out, std::string prefix, bool stampTime, bool stampMicro)
        : out_(out), prefix_(std::move(prefix)), time_(stampTime), micro_(stampMicro) {}

    void println(const std::string& msg) {                 // log.Println
        std::lock_guard<std::mutex> lock(mu_);              // safe like Go's
        std::string line = prefix_;
        if (time_) {
            // log.LstdFlags (date+time) / Lmicroseconds — our chrono
            // version of the flag bits (strftime is the POSIX scribe):
            auto now = std::chrono::system_clock::now();
            std::time_t t = std::chrono::system_clock::to_time_t(now);
            char buf[32];
            std::strftime(buf, sizeof buf, "%Y/%m/%d %H:%M:%S", std::localtime(&t));
            line += buf;
            if (micro_) {
                auto us = std::chrono::duration_cast<std::chrono::microseconds>(
                              now.time_since_epoch()).count() % 1000000;
                char frac[16];
                std::snprintf(frac, sizeof frac, ",%06d", static_cast<int>(us));
                line += frac;                        // log.Lmicroseconds
            }
            line += " ";
        }
        out_ << line << msg << std::endl;
    }

    void setPrefix(std::string p) {                        // log.SetPrefix
        std::lock_guard<std::mutex> lock(mu_);
        prefix_ = std::move(p);
    }

private:
    std::ostream& out_;
    std::string prefix_;
    bool time_, micro_;
    std::mutex mu_;                                        // std::mutex, not
};                                                       //   sync.Mutex:
                                                          //   same, from <mutex>

int main() {
    // Go:   log.Println("standard logger")  — the default logger writes
    // to stderr WITH timestamp. stdlib equivalent: none — so the first
    // thing every C++ project writes is exactly this 40-line file.
    Logger standard(std::cout, "", true, false);
    standard.println("standard logger");

    Logger micro(std::cout, "", true, true);               // SetFlags(Lmicroseconds)
    micro.println("with micro");

    // Go:   mylog := log.New(os.Stdout, "my:", log.LstdFlags)
    Logger mylog(std::cout, "my:", true, false);
    mylog.println("from mylog");

    // Go:   mylog.SetPrefix("ohmy:")
    mylog.setPrefix("ohmy:");
    mylog.println("from mylog");

    // Go:   var buf bytes.Buffer; buflog := log.New(&buf, "buf:", ...);
    //       buflog.Println("hello"); fmt.Print("from buflog:", buf.String())
    // Logging into a STRING: std::ostringstream is Go's bytes.Buffer —
    // any std::ostream& destination makes the logger testable, which is
    // exactly WHY Go's log.New takes an io.Writer. Design lesson shared.
    std::ostringstream buf;
    Logger buflog(buf, "buf:", true, false);
    buflog.println("hello");
    std::cout << "from buflog:" << buf.str() << std::endl;

    // Go:   slog.NewJSONHandler(os.Stderr, nil) — STRUCTURED logging:
    // fields as key-value pairs emitted as JSON. stdlib C++ has no JSON
    // either (see Json topic), so we hand-format — real projects use
    // spdlog's basic_logger_mt or dump JSON manually.
    auto slogLine = [](const std::string& level, const std::string& msg,
                       const std::string& fields) {
        auto now = std::chrono::system_clock::now();
        std::time_t t = std::chrono::system_clock::to_time_t(now);
        char ts[32];
        std::strftime(ts, sizeof ts, "%Y-%m-%dT%H:%M:%SZ", std::gmtime(&t));
        std::cout << "{\"time\":\"" << ts << "\",\"level\":\"" << level
                  << "\",\"msg\":\"" << msg << "\"" << fields << "}" << std::endl;
    };
    slogLine("INFO", "hi there", "");                      // myslog.Info("hi there")
    slogLine("INFO", "hello again", R"(,"key":"val","age":25)");

    // What the real log package (and spdlog) adds on top of our 60
    // lines: levels with filtering, async sinks, rotation, callers
    // (file/line needs C++20's std::source_location — a strong "upgrade
    // to c++20" feature), and color. If a project has 100 files and
    // zero log lines, this is the file to show them.
}
