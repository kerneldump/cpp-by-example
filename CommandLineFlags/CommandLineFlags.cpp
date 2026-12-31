// C++ has no flag parser in its standard library, so we use header-only
// `cxxopts` (fetched via `make deps`) to mirror Go's `flag` package. Try:
// `make run ARGS="--word hello --bool --numb 13 765 emails"`.
#include <cxxopts.hpp>

#include <iostream>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    // Register typed options with default values and collect trailing
    // non-flag arguments in `"positional"` (analogous to `flag.Args()`).
    cxxopts::Options options("CommandLineFlags", "Go-by-example flags port");
    options.add_options()
        ("word", "a string", cxxopts::value<std::string>()->default_value("foo"))
        ("numb", "an int", cxxopts::value<int>()->default_value("42"))
        ("bool", "a bool", cxxopts::value<bool>()->default_value("false"))
        ("svar", "a string var", cxxopts::value<std::string>()->default_value("bar"))
        ("h,help", "print usage")
        ("positional", "", cxxopts::value<std::vector<std::string>>());
    options.parse_positional({"positional"});

    // `options.parse` throws on unrecognized or malformed flags; catch and
    // print help text much like `flag.ExitOnError`.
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

        // Check `results.count("positional")` before reading so a bare
        // invocation without trailing arguments yields an empty vector.
        std::vector<std::string> tail;
        if (results.count("positional"))
            tail = results["positional"].as<std::vector<std::string>>();
        std::cout << "non-flag arguments: " << tail.size() << std::endl;
        for (std::size_t i = 0; i < tail.size(); ++i)
            std::cout << i + 1 << ": " << tail[i] << std::endl;

        std::cout << "svar: " << results["svar"].as<std::string>() << std::endl;
    } catch (const cxxopts::exceptions::exception& e) {
        std::cout << "error parsing flags: " << e.what() << std::endl;
        std::cout << options.help() << std::endl;
        return 1;
    }
}
