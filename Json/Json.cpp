// C++ has no JSON support in its standard library; `nlohmann/json` (single
// header, fetched via `make deps`) is the most widely used library alternative
// to Go's `encoding/json`.
#include <nlohmann/json.hpp>

#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using nlohmann::json;

// Go's `json.Marshal` inspects exported struct fields via runtime reflection.
// Without reflection in C++17, `NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE` generates
// `to_json`/`from_json` hooks at compile time using the exact member names.
struct response1 {
    int Page;
    std::vector<std::string> Fruits;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(response1, Page, Fruits)

// To rename keys like Go's `` `json:"page"` `` struct tags, provide a custom
// `to_json` function.
struct response2 {
    int Page;
    std::vector<std::string> Fruits;
};
inline void to_json(json& j, const response2& r) {
    j = json{{"page", r.Page}, {"fruits", r.Fruits}};
}

int main() {
    // Encode built-in scalar, vector, and map types with `json(...).dump()`.
    std::cout << json(true).dump() << std::endl;
    std::cout << json(1).dump() << std::endl;
    std::cout << json(2.34).dump() << std::endl;
    std::cout << json("gopher").dump() << std::endl;

    std::cout << json(std::vector<std::string>{"apple", "peach", "pear"}).dump()
              << std::endl;

    std::map<std::string, int> mapD{{"apple", 5}, {"lettuce", 7}};
    std::cout << json(mapD).dump() << std::endl;

    // `response1` serializes member names (`"Page"`, `"Fruits"`), while
    // `response2` uses custom lowercase keys (`"page"`, `"fruits"`).
    response1 res1{1, {"apple", "peach", "pear"}};
    std::cout << json(res1).dump() << std::endl;

    response2 res2{1, {"apple", "peach", "pear"}};
    std::cout << json(res2).dump() << std::endl;

    // `json::parse` decodes a JSON string (`json.Unmarshal`), throwing on
    // malformed input or missing `.at()` keys.
    auto j = json::parse(R"({"page":1,"fruits":["apple","peach","pear"]})");
    response2 r2{};
    j.at("page").get_to(r2.Page);
    r2.Fruits = j["fruits"];
    std::cout << r2.Page << std::endl;
    for (const auto& f : r2.Fruits) std::cout << f << std::endl;

    // `operator>>` decodes directly from any `std::istream` (`json.NewDecoder`).
    std::istringstream in(R"({"Name":"Etienne","Age":30,"Emails":[]})");
    json p;
    in >> p;
    std::cout << p["Name"] << " " << p["Age"] << std::endl;
}
