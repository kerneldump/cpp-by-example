// TEXT TEMPLATES — the gobyexample "Text Templates" page: text/template
// with {{.}}, {{.Name}}, {{if .}}/{{else}}, {{range .}}, template.Must,
// and Execute against string/int/slice/struct/map.

// There is NO text/template in the C++ stdlib — not even close (no
// reflection to template over). The real-library answer is inja
// (jinja-style syntax on nlohmann/json data; same family as the
// inja/json pair used for Json). Fetched by make deps (two single
// headers, curl — the Json topic's pattern, doubled).
//
// THE structural difference, one sentence: Go templates take a DATA
// VALUE ({{.}} = the whole argument, fields via reflection); inja
// templates take a keyed JSON CONTEXT ({{ value }} = that key). C++
// can't reflect over your structs, so ALL data must become JSON first
// — which is also why the struct/map distinction this page demos
// (t2.Execute on a struct and on a map, same template) simply
// DISAPPEARS: both are json objects before the template ever sees them.
#include <inja/inja.hpp>

#include <iostream>
#include <string>

using nlohmann::json;

int main() {
    inja::Environment env;                         // text/template's Engine

    // ---- Go: t1 := template.Must(template.New("t1").Parse("Value: {{.}}\n"))
    // template.Must = parse-or-panic: inja's parse THROWS on bad syntax,
    // so Must ≈ "let it throw" (the Panic topic, in template clothing).
    // Go's {{.}} (the whole dot) has no inja spelling — data must be
    // given a KEY, and that's the port tax, once:
    auto t1 = env.parse("Value: {{ value }}\n");
    json d;
    d["value"] = "some text";
    std::cout << env.render(t1, d);                // t1.Execute(os.Stdout,
    d["value"] = 5;                                //  "some text") / , 5
    std::cout << env.render(t1, d);                // Value: 5
    d["value"] = json::array({"Go", "Rust", "C++", "C#"});
    std::cout << env.render(t1, d);
    // inja: Value: ["Go","Rust","C++","C#"]
    // Go:   Value: [Go Rust C++ C#] — Go prints slices with its OWN
    // value formatter (%v); inja dumps JSON (quotes in). The two
    // template engines disagree because their DATA models disagree:
    // Go's is the language's, inja's is JSON's.

    // ---- Go: Create := func(name, t string) *template.Template — the ----
    // ----     pre-parse helper (parse once, execute many)             ----
    auto create = [&](const std::string& /*name*/, const std::string& t) {
        return env.parse(t);                       // template.Must(…Parse(t))
    };

    // ---- t2: "Name: {{.Name}}\n" — field access ------------------
    auto t2 = create("t2", "Name: {{ name }}\n");
    // Go's struct argument (anonymous struct with field Name):
    struct { std::string Name; } jane{"Jane Doe"};
    std::cout << env.render(t2, json{{"name", jane.Name}});   // Name: Jane Doe
    // Go's map[string]string argument:
    std::cout << env.render(t2, json{{"name", "Mickey Mouse"}});
    // In Go these two exercise DIFFERENT code paths (reflect Field vs
    // MapIndex); in C++ they're the same json object — the field/map
    // duality Go keeps alive, JSON erases. (Production C++: the Json
    // topic's to_json(jane) ADL hook is the honest "struct → template
    // data" step, which is what Go's reflection gives you for free.)

    // ---- t3: "{{if . -}} yes {{else -}} no {{end}}" — conditionals ----
    // TWO divergences in one line:
    //   Go's {{if x}} tests TRUTHINESS ("" false, 0 false, nil false)
    //   inja's {% if x %} tests DEFINEDNESS ("" is defined → true!)
    // — the same trap as Go's `if x != ""` vs C's truthiness, so the
    // port spells the test out (and reviewers can see it):
    auto t3 = create("t3", "{% if value != \"\" %}yes{% else %}no{% endif %}\n");
    d["value"] = "not empty";
    std::cout << env.render(t3, d);                // yes
    d["value"] = "";
    std::cout << env.render(t3, d);                // no
    // (Go's -}} trims whitespace; inja's {% %} tags don't emit
    //  whitespace at all — same feature, opposite default.)

    // ---- t4: "Range: {{range .}}{{.}} {{end}}" — the loop ----
    auto t4 = create("t4", "Range: {% for x in items %}{{ x }} {% endfor %}\n");
    d["items"] = json::array({"Go", "Rust", "C++", "C#"});
    std::cout << env.render(t4, d);                // Range: Go Rust C++ C#
    // Go rebinds the DOT inside {{range}} ({{.}} = element); inja
    // requires a loop VARIABLE name — a bigger deal than it looks:
    // dot-rebinding lets Go templates nest blindly, named scopes force
    // every level to know its variable names (jinja learned this from
    // 15 years of template engines; Go learned it from Lisp).

    // What text/template has that this port shows NO version of, ranked:
    //   pipelines  {{.Name | upper}}         — inja: functions upper(name)
    //   methods on data: {{.String}}         — impossible (no reflection;
    //                                          the data CAN'T answer)
    //   html/template (context-aware escape) — NO C++ lib ships Go's
    //                                          auto-escaping; every C++
    //                                          web stack hand-rolls XSS
    //                                          filtering. The single
    //                                          biggest loss in this
    //                                          topic's port — Go made
    //                                          safe HTML a stdlib import.
    //   template.Must panic                 — env.parse throws ✓ parity
}
