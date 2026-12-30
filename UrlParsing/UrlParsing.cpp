// URL PARSING — the gobyexample page: url.Parse("postgres://user:pass@
// host.com:5432/path?k=v#f"), u.Scheme/User/Host/Path/Fragment,
// net.SplitHostPort, url.ParseQuery, m["k"][0].

// stdlib verdict: ZERO URL support. Not even percent-decoding. The
// cpp-httplib we fetched for HttpClient PARSES urls internally but
// exposes only its query helper. So: hand-rolled parser (the honest
// port — every C++ web project has one of these, or links ada/llhttp),
// written component by component so each Go field has a line:
#include <algorithm>
#include <iostream>
#include <map>
#include <string>
#include <vector>

struct URL {                                     // Go's url.URL struct
    std::string scheme, userinfo, host, port, path, query, fragment;
};

// url.Parse(s) — RFC 3986's grammar in find() calls, FIRST-SEEN order:
//   scheme "://" [userinfo "@"] host [":" port] [path] ["?" query] ["#" frag]
URL parseURL(const std::string& s) {
    URL u;
    size_t pos = 0;
    if (auto p = s.find("://"); p != std::string::npos) {
        u.scheme = s.substr(0, p);               // postgres
        pos = p + 3;
    }
    // npos-as-size lets min() work with the sentinels (the C way to
    // write "first of these, or end-of-string"):
    auto at = [&](char c) { size_t x = s.find(c, pos);
                            return x == std::string::npos ? s.size() : x; };
    size_t qPos = at('?'), fPos = at('#'), slashPos = at('/');
    size_t authEnd = std::min({slashPos, qPos, fPos, s.size()});
    std::string auth = s.substr(pos, authEnd - pos);
    if (auto a = auth.find('@'); a != std::string::npos) {
        u.userinfo = auth.substr(0, a);          // user:pass (u.User)
        auth = auth.substr(a + 1);
    }
    // net.SplitHostPort, LAST colon. IPv6 hosts contain colons, so the
    // split colon must come AFTER the ']' that closes the bracketed
    // host — checking merely "no ] anywhere" left "[::1]:5432" whole
    // with an empty port (Go's SplitHostPort gives host "[::1]", port
    // "5432"; it strips the brackets from the returned host too):
    if (auto c = auth.rfind(':'); c != std::string::npos &&
        (auth.find(']') == std::string::npos || c > auth.find(']'))) {
        u.host = auth.substr(0, c);              // host.com
        u.port = auth.substr(c + 1);             // 5432
        if (u.host.size() > 1 && u.host.front() == '[' &&
            u.host.back() == ']')                // "[::1]" → "::1", as
            u.host = u.host.substr(1, u.host.size() - 2);  //  SplitHostPort
    } else {
        u.host = auth;                           // no port → Go gives ""
    }
    if (slashPos < std::min(qPos, fPos))         // /path
        u.path = s.substr(slashPos, std::min(qPos, fPos) - slashPos);
    // Existence FIRST, then order: at() returns s.size() for ABSENT
    // delimiters, so the old `qPos <= fPos` was TRUE when both were
    // missing — substr(size()+1, SIZE_MAX) threw std::out_of_range on
    // every query-less URL (latent: main only parsed the k=v one).
    // substr(pos > size()) THROWS; substr(pos == size()) returns "".
    if (qPos < s.size() && qPos < fPos)          // ?query
        u.query = s.substr(qPos + 1, fPos - qPos - 1);
    if (fPos < s.size() && s[fPos] == '#')       // #f
        u.fragment = s.substr(fPos + 1);
    return u;
}

// Go's u.User.Username() / u.User.Password():
std::string username(const URL& u) { return u.userinfo.substr(0, u.userinfo.find(':')); }
std::string password(const URL& u) {
    auto c = u.userinfo.find(':');
    return c == std::string::npos ? "" : u.userinfo.substr(c + 1);
}

// url.ParseQuery → map[string][]string (Go's Values: ONE KEY CAN HAVE
// MANY VALUES — k=a&k=b is legal, the [] is not paranoia):
std::map<std::string, std::vector<std::string>> parseQuery(const std::string& q) {
    std::map<std::string, std::vector<std::string>> m;
    size_t pos = 0;
    while (pos < q.size()) {
        size_t amp = q.find('&', pos);
        std::string kv = q.substr(pos, amp == std::string::npos ? amp : amp - pos);
        if (auto eq = kv.find('='); eq != std::string::npos)
            m[kv.substr(0, eq)].push_back(kv.substr(eq + 1));   // m[k]=[…,v]
        else if (!kv.empty())
            m[kv].push_back("");                 // "?flag" → [""], Go same
        pos = amp == std::string::npos ? q.size() : amp + 1;
    }
    return m;
}

int main() {
    const std::string s = "postgres://user:pass@host.com:5432/path?k=v#f";
    URL u = parseURL(s);                          // u, err := url.Parse(s)

    std::cout << u.scheme << std::endl;           // fmt.Println(u.Scheme)
    std::cout << u.userinfo << std::endl;         // fmt.Println(u.User) —
                                                  //  Go's User.String()
                                                  //  prints "user:pass"
    std::cout << username(u) << std::endl;        // u.User.Username()
    std::cout << password(u) << std::endl;        // p, _ := u.User.Password()
    std::cout << u.host;                          // u.Host — Go prints the
    if (!u.port.empty()) std::cout << ":" << u.port;   //  WHOLE "host:port"
    std::cout << std::endl;
    std::cout << u.host << std::endl;             // host, port, _ :=
    std::cout << u.port << std::endl;             //  net.SplitHostPort(u.Host)
    std::cout << u.path << std::endl;             // u.Path
    std::cout << u.fragment << std::endl;         // u.Fragment
    std::cout << u.query << std::endl;            // u.RawQuery
    auto m = parseQuery(u.query);                 // m, _ := url.ParseQuery(…)
    std::cout << "map[";                          // Go's Values print:
    bool first = true;                            //  map[k:[v]]
    for (auto& [k, vs] : m) {
        std::cout << (first ? "" : " ") << k << ":[";
        for (size_t i = 0; i < vs.size(); ++i) std::cout << (i ? " " : "") << vs[i];
        std::cout << "]";
        first = false;
    }
    std::cout << "]" << std::endl;
    std::cout << m["k"][0] << std::endl;          // m["k"][0] — the [] in
    //   Values is why m["k"][0] not m["k"]: Go's map lookups RETURN the
    //   zero value on miss (empty []string), and [0] on that PANICS —
    //   the same nil-map-writing trap as Maps, wearing URL clothes.
    //   C++'s twin: m["k"][0] on a missing key is UB (operator[]
    //   default-constructs an empty vector, [0] reads past it). The
    //   port that survives bad input in BOTH languages checks the
    //   length first. That's the whole topic in one footgun.

    // No percent-decoding here (Go's url.PathUnescape) — one more
    // stdlib-absent feature; and no WHATWG conformance either (Go's
    // url.Parse is RFC-blessed; ada is the C++ library that matches
    // Go's confidence, used by Node's URL today).

    // Regression guard for both bugs above: a URL with NO query and NO
    // fragment used to throw std::out_of_range (absent-delimiter
    // sentinels slipped through the slicing math), and an IPv6 host
    // with a port lost its port. Go's url.Parse handles both fine:
    URL plain = parseURL("http://example.com/path");      // used to THROW
    std::cout << "no-query url: " << plain.scheme << "://"
              << plain.host << plain.path
              << " query-len=" << plain.query.size()
              << " frag-len=" << plain.fragment.size() << std::endl;
    URL v6 = parseURL("http://[::1]:5432/db");             // used to lose :5432
    std::cout << "ipv6 url: host=" << v6.host << " port=" << v6.port
              << " path=" << v6.path << std::endl;         // host=::1 port=5432
}
