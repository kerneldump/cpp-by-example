// C++ has no `text/template` in its standard library because it lacks runtime
// struct reflection. A common third-party choice is `inja` (`make deps`), which
// renders Jinja-style templates against `nlohmann::json` objects.
#include <inja/inja.hpp>

#include <iostream>
#include <string>

using nlohmann::json;

int main() {
    inja::Environment env;

    // `env.parse` compiles a template and throws on syntax errors (analogous to
    // `template.Must`). Unlike Go's `{{.}}`, `inja` reads named keys from a
    // JSON object, and arrays render in JSON syntax rather than Go's `%v` format.
    auto t1 = env.parse("Value: {{ value }}\n");
    json d;
    d["value"] = "some text";
    std::cout << env.render(t1, d);
    d["value"] = 5;
    std::cout << env.render(t1, d);
    d["value"] = json::array({"Go", "Rust", "C++", "C#"});
    std::cout << env.render(t1, d);

    // Helper mirroring `Create := func(name, t string) *template.Template`.
    auto create = [&](const std::string& /*name*/, const std::string& t) {
        return env.parse(t);
    };

    // Because structs and maps are both serialized to `json` objects before
    // rendering, the same `{{ name }}` field syntax works for both.
    auto t2 = create("t2", "Name: {{ name }}\n");
    struct { std::string Name; } jane{"Jane Doe"};
    std::cout << env.render(t2, json{{"name", jane.Name}});
    std::cout << env.render(t2, json{{"name", "Mickey Mouse"}});

    // Go's `{{if .}}` checks truthiness (empty string is false), whereas
    // `inja`'s `{% if value %}` checks whether the key exists, so we compare
    // against `""` explicitly.
    auto t3 = create("t3", "{% if value != \"\" %}yes{% else %}no{% endif %}\n");
    d["value"] = "not empty";
    std::cout << env.render(t3, d);
    d["value"] = "";
    std::cout << env.render(t3, d);

    // `{% for x in items %}` iterates over arrays like Go's `{{range .}}`,
    // binding an explicit loop variable instead of rebinding `.`.
    auto t4 = create("t4", "Range: {% for x in items %}{{ x }} {% endfor %}\n");
    d["items"] = json::array({"Go", "Rust", "C++", "C#"});
    std::cout << env.render(t4, d);
}
