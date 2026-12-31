// C++ has no XML support in its standard library or struct-tag reflection like
// Go's `encoding/xml`. We use `pugixml` (fetched via `make deps`) and write
// explicit DOM mapping functions in place of `xml:"..."` field tags.
#include <pugixml.hpp>

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

struct Plant {
    int id = 0;
    std::string name;
    std::vector<std::string> origin;

    std::string str() const {
        std::string r = "Plant id=" + std::to_string(id) + ", name=" + name +
                        ", origin=[";
        for (size_t i = 0; i < origin.size(); ++i)
            r += (i ? " " : "") + origin[i];
        return r + "]";
    }
};

// `marshalPlant` mirrors `xml.MarshalIndent(coffee, " ", "  ")`, mapping `id`
// to an attribute (`xml:"id,attr"`) and `origin` entries to repeated elements.
std::string marshalPlant(const Plant& p) {
    pugi::xml_document doc;
    auto root = doc.append_child("plant");
    root.append_attribute("id") = p.id;
    root.append_child("name").text().set(p.name.c_str());
    for (const auto& o : p.origin)
        root.append_child("origin").text().set(o.c_str());

    std::ostringstream os;
    doc.print(os, "  ");
    std::string out, line;
    std::istringstream iss(os.str());
    while (std::getline(iss, line))
        out += " " + line + "\n";
    return out;
}

// `unmarshalPlant` parses the XML document back into a `Plant`, throwing on
// malformed input where Go's `xml.Unmarshal` returns an error.
Plant unmarshalPlant(const std::string& xml) {
    pugi::xml_document doc;
    if (!doc.load_string(xml.c_str()))
        throw std::runtime_error("xml parse");
    Plant p;
    auto root = doc.child("plant");
    p.id = root.attribute("id").as_int();
    p.name = root.child("name").text().as_string();
    for (auto o = root.child("origin"); o; o = o.next_sibling("origin"))
        p.origin.push_back(o.text().as_string());
    return p;
}

int main() {
    Plant coffee;
    coffee.id = 27;
    coffee.name = "Coffee";
    coffee.origin = {"Ethiopia", "Brazil"};

    std::string out = marshalPlant(coffee);
    std::cout << out;

    // Prepend a standard XML declaration, matching `xml.Header + string(out)`.
    std::cout << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n" << out;

    Plant p = unmarshalPlant(out);
    std::cout << p.str() << std::endl;

    // Where Go's `xml:"parent>child>plant"` tag creates intermediate elements
    // automatically, `pugixml` builds `<nesting><parent><child>` explicitly.
    Plant tomato;
    tomato.id = 81;
    tomato.name = "Tomato";
    tomato.origin = {"Mexico", "California"};

    pugi::xml_document doc;
    auto nesting = doc.append_child("nesting");
    auto parent = nesting.append_child("parent");
    auto child = parent.append_child("child");
    for (const Plant* pl : {&coffee, &tomato}) {
        auto plant = child.append_child("plant");
        plant.append_attribute("id") = pl->id;
        plant.append_child("name").text().set(pl->name.c_str());
        for (const auto& o : pl->origin)
            plant.append_child("origin").text().set(o.c_str());
    }
    std::ostringstream os;
    doc.print(os, "  ");
    std::string line;
    std::istringstream iss2(os.str());
    while (std::getline(iss2, line))
        std::cout << " " + line + "\n";
}
