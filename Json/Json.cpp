// JSON — encoding and decoding — the gobyexample "JSON" page
// (json.Marshal of bools/ints/floats/strings/slices/maps, structs via
// field names and `json:"tag"` tags, Unmarshal, stream decoding).

// stdlib: NOTHING (no JSON, no XML, no HTTP — the Go stdlib's superpower
// is exactly the list of things C++ punts on). Real C++ overwhelmingly
// uses nlohmann/json (MIT, single header, `make deps`): an expression
// template DSL + ADL-based (de)serialization.
#include <nlohmann/json.hpp>   // via `make deps`

#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using nlohmann::json;

// Go's Marshal of a plain struct uses EXPORTED FIELD NAMES (reflection).
// Go:   type response1 struct { Page int; Fruits []string }
//       → {"Page":1,"Fruits":[…]}
// The C++ mirror of the exported-name rule: the MEMBER NAMES the macro
// below are given become the JSON keys, verbatim.
struct response1 {
    int Page;
    std::vector<std::string> Fruits;
};
// nlohmann's analogue of Go's reflection: a MACRO (no reflection in
// C++ — this is "Go's encoding/json at compile time"). The macro
// generates to_json/from_json found by ADL, i.e. the same mechanism
// nlohmann uses for all types.
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(response1, Page, Fruits)

// Go's TAGGED struct: `json:"page"` renames the key. Tags had no C++
// counterpart until C++26 reflection (finally arriving); in nlohmann
// the equivalent is a hand-written to_json — OUR stand-in for a struct
// tag. So response1 prints {"Page":…} (member names as keys) and
// response2 prints {"page":…} (tag-renamed): the Go page's contrast,
// actually visible:
struct response2 {
    int Page;
    std::vector<std::string> Fruits;
};
inline void to_json(json& j, const response2& r) {   // hand-written tags:
    j = json{{"page", r.Page}, {"fruits", r.Fruits}};
}

int main() {
    // Go:   json.Marshal(true) → "true"; Marshal(1) → "1"; Marshal(2.34)
    //       → "2.34"; Marshal("gopher") → "\"gopher\""
    // nlohmann's DSL: json(value) or the literal-agnostic dump():
    std::cout << json(true).dump() << std::endl;      // true
    std::cout << json(1).dump() << std::endl;         // 1
    std::cout << json(2.34).dump() << std::endl;      // 2.34
    std::cout << json("gopher").dump() << std::endl;  // "gopher"

    // Go:   json.Marshal([]string{"apple","peach","pear"}) → JSON array
    std::cout << json(std::vector<std::string>{"apple", "peach", "pear"}).dump()
              << std::endl;

    // Go:   json.Marshal(map[string]int{...}) → JSON object
    // (std::map<string,int> has the same shape — nlohmann serializes it
    //  directly; note it sorts keys, Go's map marshals SORTED too.)
    std::map<std::string, int> mapD{{"apple", 5}, {"lettuce", 7}};
    std::cout << json(mapD).dump() << std::endl;

    // Go:   json.Marshal(res1D) → {"Page":1,"Fruits":["apple",...]}
    response1 res1{1, {"apple", "peach", "pear"}};
    std::cout << json(res1).dump() << std::endl;

    // Go:   json.Marshal(res2D) → {"page":1,"fruits":[...]}  (tag-renamed)
    response2 res2{1, {"apple", "peach", "pear"}};
    std::cout << json(res2).dump() << std::endl;

    // Go:   json.Unmarshal(data, &r2); err handling
    auto j = json::parse(R"({"page":1,"fruits":["apple","peach","pear"]})");
    response2 r2{};
    j.at("page").get_to(r2.Page);      // .at = "required key, throws
    r2.Fruits = j["fruits"];           //   missing" ≈ Go's stricter cousin"
    std::cout << r2.Page << std::endl;
    for (const auto& f : r2.Fruits) std::cout << f << std::endl;

    // Go's stream decoding (json.NewDecoder(os.Stdin).Decode(&p)) —
    // nlohmann parses from any istream the same way:
    //   json j; std::cin >> j;   — operator>> for streams.
    std::istringstream in(R"({"Name":"Etienne","Age":30,"Emails":[]})");
    json p; in >> p;
    std::cout << p["Name"] << " " << p["Age"] << std::endl;

    // The Go→C++ JSON delta in one line: encoding/json looks at your
    // struct AT RUNTIME (reflection + tags); nlohmann generates the
    // mapping AT COMPILE TIME (macro or hand-written to_json). Same
    // result, opposite mechanism — and the reason the C++ community
    // keeps a close eye on P2996 (C++26 reflection), which would make
    // NLOHMANN_DEFINE_TYPE_* finally unnecessary.
}
