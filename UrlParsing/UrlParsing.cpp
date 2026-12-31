// C++ has no URL parser in its standard library (production projects often use
// libraries like `ada-url` or Boost.URL), so we split RFC 3986 components and
// query parameters directly with `std::string` searches.
#include <algorithm>
#include <iostream>
#include <map>
#include <string>
#include <vector>

struct URL {
    std::string scheme, userinfo, host, port, path, query, fragment;
};

// Parse `scheme://[user:pass@]host[:port][/path][?query][#fragment]`, keeping
// bracketed IPv6 literals (`[::1]:5432`) intact when splitting `host` and `port`.
URL parseURL(const std::string& s) {
    URL u;
    size_t pos = 0;
    if (auto p = s.find("://"); p != std::string::npos) {
        u.scheme = s.substr(0, p);
        pos = p + 3;
    }
    auto at = [&](char c) {
        size_t x = s.find(c, pos);
        return x == std::string::npos ? s.size() : x;
    };
    size_t qPos = at('?'), fPos = at('#'), slashPos = at('/');
    size_t authEnd = std::min({slashPos, qPos, fPos, s.size()});
    std::string auth = s.substr(pos, authEnd - pos);
    if (auto a = auth.find('@'); a != std::string::npos) {
        u.userinfo = auth.substr(0, a);
        auth = auth.substr(a + 1);
    }
    if (auto c = auth.rfind(':'); c != std::string::npos &&
        (auth.find(']') == std::string::npos || c > auth.find(']'))) {
        u.host = auth.substr(0, c);
        u.port = auth.substr(c + 1);
    } else {
        u.host = auth;
    }
    if (u.host.size() > 1 && u.host.front() == '[' && u.host.back() == ']')
        u.host = u.host.substr(1, u.host.size() - 2);
    if (slashPos < std::min(qPos, fPos))
        u.path = s.substr(slashPos, std::min(qPos, fPos) - slashPos);
    if (qPos < s.size() && qPos < fPos)
        u.query = s.substr(qPos + 1, fPos - qPos - 1);
    if (fPos < s.size() && s[fPos] == '#')
        u.fragment = s.substr(fPos + 1);
    return u;
}

std::string username(const URL& u) {
    return u.userinfo.substr(0, u.userinfo.find(':'));
}
std::string password(const URL& u) {
    auto c = u.userinfo.find(':');
    return c == std::string::npos ? "" : u.userinfo.substr(c + 1);
}

// `parseQuery` mirrors `url.ParseQuery`, mapping each key to a `std::vector`
// of values so repeated keys (`k=a&k=b`) preserve all entries.
std::map<std::string, std::vector<std::string>> parseQuery(const std::string& q) {
    std::map<std::string, std::vector<std::string>> m;
    size_t pos = 0;
    while (pos < q.size()) {
        size_t amp = q.find('&', pos);
        std::string kv = q.substr(pos, amp == std::string::npos ? amp : amp - pos);
        if (auto eq = kv.find('='); eq != std::string::npos)
            m[kv.substr(0, eq)].push_back(kv.substr(eq + 1));
        else if (!kv.empty())
            m[kv].push_back("");
        pos = amp == std::string::npos ? q.size() : amp + 1;
    }
    return m;
}

int main() {
    const std::string s = "postgres://user:pass@host.com:5432/path?k=v#f";
    URL u = parseURL(s);

    // Inspect the scheme, credentials, `host:port`, path, fragment, and query.
    std::cout << u.scheme << std::endl;
    std::cout << u.userinfo << std::endl;
    std::cout << username(u) << std::endl;
    std::cout << password(u) << std::endl;
    std::cout << u.host;
    if (!u.port.empty()) std::cout << ":" << u.port;
    std::cout << std::endl;
    std::cout << u.host << std::endl;
    std::cout << u.port << std::endl;
    std::cout << u.path << std::endl;
    std::cout << u.fragment << std::endl;
    std::cout << u.query << std::endl;

    auto m = parseQuery(u.query);
    std::cout << "map[";
    bool first = true;
    for (auto& [k, vs] : m) {
        std::cout << (first ? "" : " ") << k << ":[";
        for (size_t i = 0; i < vs.size(); ++i) std::cout << (i ? " " : "") << vs[i];
        std::cout << "]";
        first = false;
    }
    std::cout << "]" << std::endl;
    std::cout << m["k"][0] << std::endl;

    // Also verify URLs without query/fragment delimiters and bracketed IPv6
    // hosts with ports.
    URL plain = parseURL("http://example.com/path");
    std::cout << "no-query url: " << plain.scheme << "://"
              << plain.host << plain.path
              << " query-len=" << plain.query.size()
              << " frag-len=" << plain.fragment.size() << std::endl;
    URL v6 = parseURL("http://[::1]:5432/db");
    std::cout << "ipv6 url: host=" << v6.host << " port=" << v6.port
              << " path=" << v6.path << std::endl;
}
