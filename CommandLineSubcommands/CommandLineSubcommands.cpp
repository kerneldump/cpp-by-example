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
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>

// Go's pattern: one config struct shared by all subcommands. Plain
// struct here — in Go each FlagSet WRITES into the shared config;
// here the subcommand handlers own their parsing.
int main(int argc, char* argv[]) {
    // Go:   pingFS := flag.NewFlagSet("ping", flag.ExitOnError)
    //       pingN := pingFS.Int("n", 3, "number of pings")
    // ping handler: scans argv for "-n <count>" (Go's flag syntax is
    // -n 3 or -n=3; we accept "-n" + next arg), default 3.
    auto pingCmd = [](const std::vector<std::string>& args) {
        int count = 3;
        for (std::size_t i = 0; i + 1 < args.size(); ++i)
            if (args[i] == "-n") count = std::stoi(args[i + 1]);
        std::cout << "pinging server for " << count << " times" << std::endl;
    };

    // Go:   pongFS := flag.NewFlagSet("pong", flag.ExitOnError)
    //       customValue := pongFS.String("c", "", "custom value")
    // config default "" ⇒ "default value"; any -c value ⇒ custom.
    auto pongCmd = [](const std::vector<std::string>& args) {
        std::string custom;
        for (std::size_t i = 0; i + 1 < args.size(); ++i)
            if (args[i] == "-c") custom = args[i + 1];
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
