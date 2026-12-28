// XML — the gobyexample "XML" page: a Plant struct whose FIELD TAGS
// (`xml:"id,attr"`, `xml:"name"`, `xml:"origin"`) tell encoding/xml how
// to MarshalIndent/Unmarshal; plus a Nesting type whose tag
// `xml:"parent>child>plant"` auto-creates intermediate elements.

// The stdlib verdict is the starkest of the repo: no XML at all. The
// real library is pugixml (fetched by make deps — DOM API, no
// reflection). WHICH means Go's entire XML story — tags do the mapping
// — has NO port: a C++ struct is inert metadata to pugixml, so the
// tag↔field mapping becomes CODE you write (to_xml / from_xml below).
// That code IS what Go's struct tags are — the comparison this page
// teaches is how much ceremony reflection saves:
#include <pugixml.hpp>

#include <iostream>
#include <istream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

struct Plant {                                   // Go:
    int id;                                      //   Id     int    `xml:"id,attr"`
    std::string name;                            //   Name   string `xml:"name"`
    std::vector<std::string> origin;             //   Origin []string `xml:"origin"`
    // (no XMLName field: pugixml names the root at append_child time;
    //  Go's `xml:"plant"` tag binds the NAME to the type — a decision
    //  C++ makes at each marshal call site instead)

    // Go's String() method (fmt's Stringer — the Methods topic's
    // interface, cashing in here):
    std::string str() const {
        std::string r = "Plant id=" + std::to_string(id) + ", name=" + name +
                        ", origin=[";
        for (size_t i = 0; i < origin.size(); ++i)
            r += (i ? " " : "") + origin[i];
        return r + "]";                          // Go's %v on []string:
    }                                            //  [Ethiopia Brazil]
};

// ---- MarshalIndent(coffee, " ", "  ") — the tag-driven encoder, by hand ----
// Tag → code, line by line — THIS table is the port of `xml:"…"`:
//   `xml:"id,attr"`  → append_attribute (attribute, not element — the
//                      ",attr" suffix is the whole tag grammar's attr case)
//   `xml:"name"`     → append_child + set text (bare name = element)
//   `xml:"origin"`   → ONE child PER slice element ([]string → repeated
//                      same-name elements; Go's slice-in-XML convention)
std::string marshalPlant(const Plant& p) {
    pugi::xml_document doc;
    auto root = doc.append_child("plant");       // XMLName `xml:"plant"`
    root.append_attribute("id") = p.id;          // `xml:"id,attr"`
    root.append_child("name").text().set(p.name.c_str());       // `xml:"name"`
    for (const auto& o : p.origin)               // `xml:"origin"` (slice!)
        root.append_child("origin").text().set(o.c_str());

    std::ostringstream os;                       // MarshalIndent(_, " ", "  "):
    doc.print(os, "  ");                         //  indent "  " ✓; the
    std::string out, line;                       //  prefix " " (every line
    std::istringstream iss(os.str());            //   gets it — Go's Marshal
    while (std::getline(iss, line))              //   Indent's second arg)
        out += " " + line + "\n";                //  hand-prepended
    return out;                                  //  (istringstream, not the
}                                                //  ostringstream itself —
                                                 //  output streams don't
                                                 //  getline: gcc's error
                                                 //  said so precisely.)

// ---- Unmarshal(out, &p) — the decoder half of the same mapping ----
Plant unmarshalPlant(const std::string& xml) {
    pugi::xml_document doc;
    if (!doc.load_string(xml.c_str()))           // Unmarshal's err =
        throw std::runtime_error("xml parse");   //  bool here (pugixml
    Plant p;                                     //  returns a status struct
    auto root = doc.child("plant");              //  — load_or_default for
    p.id = root.attribute("id").as_int();        //  lenient, exceptions for
    p.name = root.child("name").text().as_string();  //  strict like Go's
    for (auto o = root.child("origin"); o;       //  Unmarshal)
         o = o.next_sibling("origin"))
        p.origin.push_back(o.text().as_string());
    return p;
}

int main() {
    Plant coffee;                                // coffee := &Plant{Id: 27,
    coffee.id = 27;                              //   Name: "Coffee"}
    coffee.name = "Coffee";                      // coffee.Origin =
    coffee.origin = {"Ethiopia", "Brazil"};      //   []string{…}

    std::string out = marshalPlant(coffee);      // out, _ := xml.MarshalIndent(…)
    std::cout << out;
    // (Go's output has NO trailing newline after </plant> until the
    //  next Println — our per-line "\n" adds one; the diff-vs-Go here is
    //  cosmetic whitespace, the STRUCTURE is identical)

    // ---- xml.Header + out — the header IS a string constant, both ----
    // ---- languages (no cleverness to port; pugixml can also emit a    ----
    // ---- node_declaration node — same bytes, Go's const is simpler):   ----
    std::cout << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n" << out;

    Plant p = unmarshalPlant(out);               // xml.Unmarshal(out, &p)
    std::cout << p.str() << std::endl;           // fmt.Println(p) — the
    //   Stringer method again: Go finds String() via the fmt.Stringer
    //   interface automatically; here main CALLS p.str() — the Methods
    //   topic's lesson (Go's implicit interface satisfaction is exactly
    //   what C++ makes you type)

    // ---- Nesting: `xml:"parent>child>plant"` — path tags ----
    // Go reads ">" as "create these wrapper elements for me". pugixml
    // has no such tag, so the wrappers are append_child'd by hand —
    // five extra lines that Go's struct tag line buys. (This is the
    // moment to be honest about the trade: the tag is ONE line but it
    // is MAGIC — invisible to the compiler, invisible to grep, wrong in
    // ways that only surface at runtime (typo'd tags = silently missing
    // elements — a whole genre of Go bug). The C++ version is verbose,
    // and every line is checkable. Reflection is not free; it's paid
    // at a different window.)
    Plant tomato;                                // tomato := &Plant{81, "Tomato"}
    tomato.id = 81;                              //
    tomato.name = "Tomato";                      // Origin = {Mexico, California}
    tomato.origin = {"Mexico", "California"};

    pugi::xml_document doc;
    auto nesting = doc.append_child("nesting");  // XMLName `xml:"nesting"`
    auto parent = nesting.append_child("parent");// the ">" path, spelled:
    auto child = parent.append_child("child");
    for (const Plant* pl : {&coffee, &tomato}) { // Plants []*Plant —
        auto plant = child.append_child("plant");//  pointers! (Go's slice
        plant.append_attribute("id") = pl->id;   //   of POINTERS shares;
        plant.append_child("name").text().set(pl->name.c_str());
        for (const auto& o : pl->origin)         //  C++'s {&coffee,&tomato}
            plant.append_child("origin").text().set(o.c_str());   //  borrows —
    }                                            //  the Pointers topic's
    std::ostringstream os;                       //  ledger, one last entry)
    doc.print(os, "  ");
    std::string line;                            // (nested indent: pugixml
    std::istringstream iss2(os.str());           //  counts depth itself —
    while (std::getline(iss2, line))             //  Go's indent arg too)
        std::cout << " " + line << "\n";

    // What Go's encoding/xml has that this port shows NO version of:
    //   CharData / cdata      — pugixml: append_child(pcdata) ✓ parity
    //   xml.Marshaler iface   — types implementing MarshalXML — no C++
    //                           equivalent (no interface dispatch on
    //                           "who can encode themselves")
    //   namespace support     — pugixml handles it; Go's is famously
    //                           painful (both langs lose here, differently)
    //   streaming (Token)     — pugixml has xml_tree_walker; SAX-style
    //                           exists in both, Go's Token is nicer
    // The verdict to keep: C++ treats XML as a LIBRARY concern, Go made
    // it a LANGUAGE-ADJACENT one (tags + reflection). After 85 topics,
    // XML is where that difference shows clearest: same 15 data points,
    // 15 lines of mapping code vs 5 invisible tag bytes.
}
