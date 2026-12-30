// This example shows how to parse command-line FLAGS — the gobyexample
// "Command-line Flags" page.

// Go's flag package (Parse/String/Int/Bool) has NO C++ standard-library
// equivalent — the stdlib can't even see argv beyond the raw array.
// We use cxxopts (MIT), the go-to header-only flags library; `make deps`
// fetches it (see Makefile). Build it like this and run:
//   make run ARGS="--word hello --bool --numb 13 765 emails"
#include <cxxopts.hpp>

#include <iostream>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    // Go:   wordPtr := flag.String("word", "foo", "a string")
    // Go returns a POINTER you later deref; cxxopts registers the
    // option and you pull the value out of the parse result. Same
    // trio (name, default, help text) either way.
    cxxopts::Options options("CommandLineFlags", "Go-by-example flags port");
    options.add_options()
        ("word", "a string", cxxopts::value<std::string>()->default_value("foo"))
        ("numb", "an int", cxxopts::value<int>()->default_value("42"))
        ("bool", "a bool", cxxopts::value<bool>()->default_value("false"))
        // Go:   var svar string;  flag.StringVar(&svar, "svar", "bar", "a string var")
        // The StringVar style (bind-to-variable instead of return-pointer)
        // maps to cxxopts' reference-binding; a default value covers it here.
        ("svar", "a string var", cxxopts::value<std::string>()->default_value("bar"))
        ("h,help", "print usage")
        // Anything not matching a flag: Go's flag.Args() after Parse().
        ("positional", "", cxxopts::value<std::vector<std::string>>());
    options.parse_positional({"positional"});

    // Go:   flag.Parse()  — dies with usage on a bad flag (ExitOnError).
    // cxxopts THROWS on a bad flag (exceptions, not os.Exit — note the
    // philosophy shift again); catch and print usage like flag would.
    try {
        auto results = options.parse(argc, argv);

        if (results.count("help")) {
            std::cout << options.help() << std::endl;
            return 0;
        }

        std::cout << "word: " << results["word"].as<std::string>() << std::endl;
        std::cout << "numb: " << results["numb"].as<int>() << std::endl;
        std::cout << std::boolalpha
                  << "bool: " << results["bool"].as<bool>() << std::endl;

        // Go:   fmt.Println("non-flag arguments:", flag.NArg())
        // Guard with count(): with NO positional args cxxopts leaves
        // "positional" value-less and .as<>() THROWS option_has_no_value
        // (exit 1 on bare `make run`!) — while Go's flag.Args() simply
        // returns an empty slice:
        std::vector<std::string> tail;
        if (results.count("positional"))
            tail = results["positional"].as<std::vector<std::string>>();
        std::cout << "non-flag arguments: " << tail.size() << std::endl;
        // Go:   for i, s := range flag.Args() { fmt.Printf("%d: %s\n", i+1, s) }
        for (std::size_t i = 0; i < tail.size(); ++i)
            std::cout << i + 1 << ": " << tail[i] << std::endl;

        std::cout << "svar: " << results["svar"].as<std::string>() << std::endl;
    } catch (const cxxopts::exceptions::exception& e) {
        // flag.ExitOnError's "unrecognized flag" + usage, via an exception.
        std::cout << "error parsing flags: " << e.what() << std::endl;
        std::cout << options.help() << std::endl;
        return 1;
    }
}
