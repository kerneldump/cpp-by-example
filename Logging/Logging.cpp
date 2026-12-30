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

// Our `log.Logger`: destination + prefix + flags, mutex-guarded. ONE
// mutex for ALL loggers (gLogMutex below), not one per instance: the
// Go log package puts a sync.Mutex inside each *log.Logger, yet two
// Go loggers sharing os.Stderr still never interleave — because a
// Logger formats its whole line and lands it as ONE w.Write, and a
// single write(2) is one kernel trip. C++ has no such line-of-defense:
// `out_ << a << b << c` is a SEQUENCE of unlocked stream ops, so two
// Loggers each holding a PRIVATE mutex can still tear a line (the
// Goroutines topic's cout race, wearing a logger's clothes).
std::mutex gLogMutex;

class Logger {
public:
    Logger(std::ostream& out, std::string prefix, bool stampTime, bool stampMicro)
        : out_(out), prefix_(std::move(prefix)), time_(stampTime), micro_(stampMicro) {}

    void println(const std::string& msg) {                 // log.Println
        std::lock_guard<std::mutex> lock(gLogMutex);       // shared, not mu_
        std::string line = prefix_;
        if (time_) {
            // log.LstdFlags (date+time) / Lmicroseconds — our chrono
            // version of the flag bits (strftime is the POSIX scribe):
            auto now = std::chrono::system_clock::now();
            std::time_t t = std::chrono::system_clock::to_time_t(now);
            std::tm tmv{};
            // localtime_r, NOT std::localtime: the standard version hands
            // back a pointer to a SHARED static tm — two threads logging
            // at once race on it (and it can return nullptr). _r =
            // reentrant, caller-owned struct. Same for gmtime_r below.
            // (Unqualified: the _r pair are POSIX, so libstdc++ keeps them
            //  outside namespace std — `::localtime_r` also works.)
            if (!localtime_r(&t, &tmv)) { out_ << line << msg << std::endl; return; }
            char buf[32];
            std::strftime(buf, sizeof buf, "%Y/%m/%d %H:%M:%S", &tmv);
            line += buf;
            if (micro_) {
                auto us = std::chrono::duration_cast<std::chrono::microseconds>(
                              now.time_since_epoch()).count() % 1000000;
                char frac[16];
                // PERIOD, not comma — log.Lmicroseconds prints
                // 2009/11/10 23:00:00.000123; a comma there was ours.
                std::snprintf(frac, sizeof frac, ".%06d", static_cast<int>(us));
                line += frac;                        // log.Lmicroseconds
            }
            line += " ";
        }
        out_ << line << msg << std::endl;
    }

    void setPrefix(std::string p) {                        // log.SetPrefix
        std::lock_guard<std::mutex> lock(gLogMutex);
        prefix_ = std::move(p);
    }

private:
    std::ostream& out_;
    std::string prefix_;
    bool time_, micro_;
};                                                       //   sync.Mutex:
                                                          //   same, from <mutex>

int main() {
    // Go:   log.Println("standard logger")  — the DEFAULT logger writes
    // to STDERR with a timestamp (os.Stderr, not Stdout — diagnostics go
    // to fd 2 so `prog 2>/dev/null` silences them and `| grep` still
    // sees errors). stdlib C++ equivalent: none — so the first thing
    // every C++ project writes is exactly this 60-line file.
    Logger standard(std::cerr, "", true, false);
    standard.println("standard logger");

    Logger micro(std::cerr, "", true, true);               // SetFlags(Lmicroseconds)
    micro.println("with micro");

    // Go:   mylog := log.New(os.Stdout, "my:", log.LstdFlags)
    // NOTE mylog goes to STDOUT — Go's page picks os.Stdout here; the
    // destination is a CONSTRUCTOR ARGUMENT, that's what makes the
    // whole design. (The old port printed it to cout while the comment
    // claimed stderr — now both agree, per-instance.)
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
    // NO trailing endl: buf.str() already ends in "\n" (println ended
    // with one), and Go's fmt.Print does not add a newline either —
    // std::endl here printed a stray blank line fmt.Print never makes.
    std::cout << "from buflog:" << buf.str();

    // Go:   slog.NewJSONHandler(os.Stderr, nil) — STRUCTURED logging:
    // fields as key-value pairs emitted as JSON. stdlib C++ has no JSON
    // either (see Json topic), so we hand-format — real projects use
    // spdlog's basic_logger_mt or dump JSON manually.
    auto slogLine = [](const std::string& level, const std::string& msg,
                       const std::string& fields) {
        auto now = std::chrono::system_clock::now();
        std::time_t t = std::chrono::system_clock::to_time_t(now);
        std::tm tmv{};
        if (!gmtime_r(&t, &tmv))                           // static-buffer
            return;                                          //  race fix again:
        char ts[32];                                         //  gmtime_r, not
        std::strftime(ts, sizeof ts, "%Y-%m-%dT%H:%M:%SZ", &tmv);   //  gmtime
        std::cerr << "{\"time\":\"" << ts << "\",\"level\":\"" << level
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
