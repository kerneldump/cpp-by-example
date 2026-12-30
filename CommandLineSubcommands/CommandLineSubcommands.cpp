// This example shows SUBCOMMANDS (`mycmd ping -n 3` / `mycmd pong -c x`)
// — the gobyexample "Command-line Subcommands" page.

// Go builds these with flag.NewFlagSet per subcommand. There is NO
// stdlib equivalent — we hand-roll the dispatcher from argv (subcommand
// routing is 10 lines; the flags library does the parsing per verb).
// Real projects use cxxopts subcommands (see CommandLineFlags) or CLI11.
//
// Try:   make run ARGS="ping -n 3"
//        make run ARGS="pong"
//        make run ARGS="pong -c custom"
#include <algorithm>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {

// flag.FlagSet.Parse(args) with flag.ExitOnError, hand-rolled for the
// one kind of flag these pages use: flags that TAKE A VALUE. v1's
// hand-scan (`++i` over `i + 1 < size()`) got four things wrong at
// once: it re-examined the consumed VALUE as a flag name next lap;
// `ping -n` (value missing) silently kept the default instead of
// exiting; `ping -bad` vanished instead of exiting — the Go page
// SHOWS these failures; and `ping -n notanumber` let std::stoi throw
// std::invalid_argument out of main (an abort, not a message).
struct Parsed { std::map<std::string, std::string> flags; };

void fail(const std::string& verb, const std::string& msg) {
    std::cerr << verb << ": " << msg << "\n";   // ExitOnError = print to
    std::exit(2);                               //  stderr, exit 2 — Go's
}                                               //  numbers, not our 1

Parsed parseFlags(const std::string& verb,
                  const std::vector<std::string>& known,
                  const std::vector<std::string>& args) {
    Parsed p;
    for (std::size_t i = 0; i < args.size(); ) {
        const std::string& a = args[i];
        if (a.empty() || a[0] != '-') break;    // Go stops flag parsing
        std::string name = a, value;            //  at the FIRST
        auto eq = a.find('=');                  //  POSITIONAL arg —
        bool inlineValue = eq != std::string::npos;   //  everything after
        if (inlineValue) {                      //  is FlagSet.Args().
            name = a.substr(0, eq);             //  (-n never fires in
            value = a.substr(eq + 1);           //   `ping x -n 3`)
        }
        if (std::find(known.begin(), known.end(), name) == known.end())
            fail(verb, "flag provided but not defined: " + name);
        if (!inlineValue) {
            if (i + 1 >= args.size()) fail(verb, "flag needs an argument: " + name);
            value = args[i + 1];
            i += 2;                             // CONSUME the value — v1's
        } else {                                //  ++i left it to be
            i += 1;                             //  re-scanned as a flag
        }
        p.flags[name] = value;
    }
    return p;
}

}  // namespace

// Go's pattern: one config struct shared by all subcommands. Plain
// struct here — in Go each FlagSet WRITES into the shared config;
// here the subcommand handlers own their parsing.
int main(int argc, char* argv[]) {
    // Go:   pingFS := flag.NewFlagSet("ping", flag.ExitOnError)
    //       pingN := pingFS.Int("n", 3, "number of pings")
    // ping handler: scans argv for "-n <count>" (Go's flag syntax is
    // -n 3 or -n=3; we accept "-n" + next arg), default 3.
    auto pingCmd = [](const std::vector<std::string>& args) {
        int count = 3;                                        // pingN :=
        auto p = parseFlags("ping", {"-n"}, args);            //  fs.Int("n",3)
        if (auto f = p.flags.find("-n"); f != p.flags.end()) {
            try {
                std::size_t pos = 0;
                count = std::stoi(f->second, &pos);
                if (pos != f->second.size()) throw std::invalid_argument("trailing");
            } catch (const std::exception&) {                 // Go's parse
                fail("ping", "invalid value \"" + f->second   //  error, near
                       + "\" for flag -n: parse error");      //  verbatim
            }
        }
        std::cout << "pinging server for " << count << " times" << std::endl;
    };

    // Go:   pongFS := flag.NewFlagSet("pong", flag.ExitOnError)
    //       customValue := pongFS.String("c", "", "custom value")
    // config default "" ⇒ "default value"; any -c value ⇒ custom.
    auto pongCmd = [](const std::vector<std::string>& args) {
        auto p = parseFlags("pong", {"-c"}, args);
        auto f = p.flags.find("-c");                          // config
        std::string custom = f == p.flags.end() ? "" : f->second;   //  default ""
        std::cout << (custom.empty() ? "ponging with default value"
                                     : "ponging with custom value: " + custom)
                  << std::endl;
    };

    // Go's dispatcher is just:
    //   if len(os.Args) > 1 { switch os.Args[1] { case "ping": pingFS.Parse(...) ... } }
    // The map is our switch — and it scales without a growing switch.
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
    // args[0] here == Go's os.Args[2:] — everything after the verb.
    it->second({argv + 2, argv + argc});
}
