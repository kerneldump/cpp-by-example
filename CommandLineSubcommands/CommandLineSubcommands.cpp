// Tools like `git` or `go` expose subcommands with their own flag sets
// (`mycmd ping -n 3`, `mycmd pong -c custom`). C++ has no standard flag parser
// (projects often use `CLI11` or `cxxopts`), so we dispatch on `argv[1]` to
// per-subcommand parsers modeled after Go's `flag.NewFlagSet`.
#include <algorithm>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {

struct Parsed { std::map<std::string, std::string> flags; };

// Match `flag.ExitOnError`: report invalid flags to `stderr` and exit with 2.
void fail(const std::string& verb, const std::string& msg) {
    std::cerr << verb << ": " << msg << "\n";
    std::exit(2);
}

// Parse `-flag value` and `-flag=value` options until the first positional
// argument, validating unknown flags and missing arguments.
Parsed parseFlags(const std::string& verb,
                  const std::vector<std::string>& known,
                  const std::vector<std::string>& args) {
    Parsed p;
    for (std::size_t i = 0; i < args.size(); ) {
        const std::string& a = args[i];
        if (a.empty() || a[0] != '-') break;
        std::string name = a, value;
        auto eq = a.find('=');
        bool inlineValue = eq != std::string::npos;
        if (inlineValue) {
            name = a.substr(0, eq);
            value = a.substr(eq + 1);
        }
        if (std::find(known.begin(), known.end(), name) == known.end())
            fail(verb, "flag provided but not defined: " + name);
        if (!inlineValue) {
            if (i + 1 >= args.size()) fail(verb, "flag needs an argument: " + name);
            value = args[i + 1];
            i += 2;
        } else {
            i += 1;
        }
        p.flags[name] = value;
    }
    return p;
}

}  // namespace

int main(int argc, char* argv[]) {
    // `ping` accepts an integer `-n` flag defaulting to 3.
    auto pingCmd = [](const std::vector<std::string>& args) {
        int count = 3;
        auto p = parseFlags("ping", {"-n"}, args);
        if (auto f = p.flags.find("-n"); f != p.flags.end()) {
            try {
                std::size_t pos = 0;
                count = std::stoi(f->second, &pos);
                if (pos != f->second.size()) throw std::invalid_argument("trailing");
            } catch (const std::exception&) {
                fail("ping", "invalid value \"" + f->second
                       + "\" for flag -n: parse error");
            }
        }
        std::cout << "pinging server for " << count << " times" << std::endl;
    };

    // `pong` accepts an optional string `-c` flag.
    auto pongCmd = [](const std::vector<std::string>& args) {
        auto p = parseFlags("pong", {"-c"}, args);
        auto f = p.flags.find("-c");
        std::string custom = f == p.flags.end() ? "" : f->second;
        std::cout << (custom.empty() ? "ponging with default value"
                                     : "ponging with custom value: " + custom)
                  << std::endl;
    };

    // Dispatch `argv[1]` against the subcommand table and forward the
    // remaining slice `{argv + 2, argv + argc}` (`os.Args[2:]`).
    const std::map<std::string, std::function<void(const std::vector<std::string>&)>>
        commands{{"ping", pingCmd}, {"pong", pongCmd}};

    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " <ping|pong> [flags]" << std::endl;
        return 1;
    }
    auto it = commands.find(argv[1]);
    if (it == commands.end()) {
        std::cout << "unknown subcommand: " << argv[1] << std::endl;
        return 1;
    }
    it->second({argv + 2, argv + argc});
}
