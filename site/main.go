// Command site renders cpp-by-example in the browser in the style of
// gobyexample.com: comment blocks become the prose column, code is
// syntax-highlighted with chroma (styled by gobyexample's own CSS),
// and the program-output pane is live — the Run button re-executes
// `make -s test` for the topic on demand.
//
// Go here plays the role it always played in this repo's story: the
// language of the TOOLING. Serving 85 examples needs ~40 lines of what
// Go's stdlib gives for free (net/http, html/template, os/exec) — a
// deliberate wink at the repo's thesis.
//
// Usage:
//
//	cd site && go run .          # serve on http://127.0.0.1:8080
//	cd site && go run . -regen   # discard cached outputs, re-run everything
//
// Topic list comes from README.md's Topics table (single source of
// truth for ordering — reorder the table, the site follows).
package main

import (
	"context"
	_ "embed"
	"flag"
	"fmt"
	"html/template"
	"log"
	"net"
	"net/http"
	"os"
	"os/exec"
	"path/filepath"
	"regexp"
	"runtime"
	"strings"
	"sync"
	"syscall"
	"time"

	"github.com/alecthomas/chroma/v2"
	"github.com/alecthomas/chroma/v2/formatters/html"
	"github.com/alecthomas/chroma/v2/lexers"
	"github.com/alecthomas/chroma/v2/styles"
)

// ---------------------------------------------------------------- config

var (
	srcFlag   = flag.String("src", ".", "repo root (directory containing README.md + topics)")
	addrFlag  = flag.String("addr", "127.0.0.1:8080", "listen address")
	regenFlag = flag.Bool("regen", false, "ignore cached outputs, re-run every example")
)

// makeTimeout caps one `make -s test` (the slowest topics tick ~3s).
const makeTimeout = 120 * time.Second

// cacheDir holds captured program outputs, one file per topic
// (gitignored — regenerated whenever the sources are newer).
func cacheDir() string { return filepath.Join(*srcFlag, ".site-cache") }

// ---------------------------------------------------------------- topics

// Topic is one rendered example.
type Topic struct {
	Name             string // directory name, e.g. "StringsAndRunes"
	Title            string // display name, e.g. "Strings and Runes"
	Docs             template.HTML
	Code             template.HTML
	Output           string
	Interactive      bool // true when the example runs a server / signal demo
	Prev, Next       *Topic
	HasPrev, HasNext bool
}

var (
	// README table rows look like: | [arrays](https://…) | [Arrays](Arrays/) | …
	readmeDirRE = regexp.MustCompile(`\]\(([A-Za-z][A-Za-z0-9]*)/\)`)
	// CamelCase → words: insert space at lower/digit→upper boundaries.
	camelRE = regexp.MustCompile(`([a-z0-9])([A-Z])`)

	// Exact Go by Example display titles where CamelCase splitting loses
	// acronyms, punctuation, or lowercase prepositions.
	titleOverrides = map[string]string{
		"IfElse":                       "If/Else",
		"RangeOverBuiltInTypes":        "Range over Built-in Types",
		"StringsAndRunes":              "Strings and Runes",
		"RangeOverIterators":           "Range over Iterators",
		"NonBlockingChannelOperations": "Non-Blocking Channel Operations",
		"RangeOverChannels":            "Range over Channels",
		"Waitgroups":                   "WaitGroups",
		"SortingByFunctions":           "Sorting by Functions",
		"Json":                         "JSON",
		"Xml":                          "XML",
		"TimeFormattingParsing":        "Time Formatting / Parsing",
		"UrlParsing":                   "URL Parsing",
		"Sha256Hashes":                 "SHA256 Hashes",
		"TemporaryFilesAndDirectories": "Temporary Files and Directories",
		"TestingAndBenchmarking":       "Testing and Benchmarking",
		"CommandLineArguments":         "Command-Line Arguments",
		"CommandLineFlags":             "Command-Line Flags",
		"CommandLineSubcommands":       "Command-Line Subcommands",
		"HttpClient":                   "HTTP Client",
		"HttpServer":                   "HTTP Server",
		"TcpServer":                    "TCP Server",
		"ExecingProcesses":             "Exec'ing Processes",
	}
)

func topicTitle(name string) string {
	if t, ok := titleOverrides[name]; ok {
		return t
	}
	return strings.ReplaceAll(camelRE.ReplaceAllString(name, "$1 $2"), "Cpp", "C++")
}

func readTopics() []Topic {
	b, err := os.ReadFile(filepath.Join(*srcFlag, "README.md"))
	if err != nil {
		log.Fatalf("site: cannot read README.md from -src=%s: %v (run from the repo root, or pass -src)", *srcFlag, err)
	}
	var topics []Topic
	seen := map[string]bool{}
	for _, m := range readmeDirRE.FindAllStringSubmatch(string(b), -1) {
		name := m[1]
		if seen[name] {
			continue
		}
		if _, err := os.Stat(filepath.Join(*srcFlag, name, name+".cpp")); err != nil {
			continue // not a topic dir (or not linked by name — skipped)
		}
		seen[name] = true
		topics = append(topics, Topic{
			Name:  name,
			Title: topicTitle(name),
		})
	}
	if len(topics) == 0 {
		log.Fatal("site: README.md lists no topics")
	}
	for i := range topics {
		if i > 0 {
			topics[i].Prev, topics[i].HasPrev = &topics[i-1], true
		}
		if i < len(topics)-1 {
			topics[i].Next, topics[i].HasNext = &topics[i+1], true
		}
	}
	return topics
}

// ---------------------------------------------------------------- parsing

// hasTrailingComment reports whether a non-comment C++ line carries an
// end-of-line `//` comment outside string literals.
func hasTrailingComment(codeLine string) bool {
	inStr := false
	escaped := false
	for i := 0; i < len(codeLine); i++ {
		c := codeLine[i]
		if escaped {
			escaped = false
			continue
		}
		if c == '\\' && inStr {
			escaped = true
			continue
		}
		if c == '"' {
			inStr = !inStr
			continue
		}
		if !inStr && c == '/' && i+1 < len(codeLine) && codeLine[i+1] == '/' {
			return true
		}
	}
	return false
}

// isCommentedCode detects a commented-out C++ statement sitting directly
// inside a code block (e.g. `// std::cout << *dangling;  // UB`).
func isCommentedCode(text string) bool {
	t := strings.TrimSpace(text)
	if strings.Contains(t, "`") {
		return false
	}
	if strings.Contains(t, " //") || strings.HasPrefix(t, "//") || strings.HasPrefix(t, "^") {
		return true
	}
	return strings.HasSuffix(t, ";") && strings.ContainsAny(t, "()={}<>")
}

// stripTrailingComment returns codeLine without any trailing `//` comment
// outside string literals, trimmed of whitespace.
func stripTrailingComment(codeLine string) string {
	inStr := false
	escaped := false
	for i := 0; i < len(codeLine); i++ {
		c := codeLine[i]
		if escaped {
			escaped = false
			continue
		}
		if c == '\\' && inStr {
			escaped = true
			continue
		}
		if c == '"' {
			inStr = !inStr
			continue
		}
		if !inStr && c == '/' && i+1 < len(codeLine) && codeLine[i+1] == '/' {
			return strings.TrimSpace(codeLine[:i])
		}
	}
	return strings.TrimSpace(codeLine)
}

// parseTopic separates a C++ example into two continuous columns:
//   - Docs (left): all full-line `//` prose blocks in reading order;
//   - Code (right): one compact, continuous highlighted C++ program
//     (keeping short inline trailing comments and commented-out code).
func parseTopic(src string) (template.HTML, template.HTML) {
	lines := strings.Split(strings.ReplaceAll(src, "\t", "    "), "\n")
	var docsBuf, codeBuf []string
	lastCodeIndent := 0
	lastHadTrailing := false
	attached := false
	sawCodeSinceDoc := false

	for _, raw := range lines {
		l := strings.TrimRight(raw, " \r")
		trimmed := strings.TrimLeft(l, " ")
		indent := len(l) - len(trimmed)
		switch {
		case trimmed == "":
			if len(codeBuf) > 0 {
				codeBuf = append(codeBuf, "")
			}
			if len(docsBuf) > 0 && docsBuf[len(docsBuf)-1] != "" {
				docsBuf = append(docsBuf, "")
			}
			attached = false
			lastHadTrailing = false
		case strings.HasPrefix(trimmed, "//"):
			text := strings.TrimPrefix(trimmed, "//")
			text = strings.TrimPrefix(text, " ")
			if attached && len(codeBuf) > 0 &&
				(indent > lastCodeIndent+4 || (lastHadTrailing && indent >= 12) || isCommentedCode(text)) {
				codeBuf = append(codeBuf, l)
				lastHadTrailing = true
				continue
			}
			if sawCodeSinceDoc && len(docsBuf) > 0 && docsBuf[len(docsBuf)-1] != "" {
				docsBuf = append(docsBuf, "")
			}
			sawCodeSinceDoc = false
			if text == "" {
				text = "\x00"
			}
			docsBuf = append(docsBuf, text)
			attached = false
			lastHadTrailing = false
		default:
			codeBuf = append(codeBuf, l)
			lastCodeIndent = indent
			lastHadTrailing = hasTrailingComment(trimmed)
			attached = true
			sawCodeSinceDoc = true
		}
	}

	cleaned := cleanCodeLines(codeBuf)
	var codeHTML template.HTML
	if len(cleaned) > 0 {
		codeHTML = highlight(strings.Join(cleaned, "\n"))
	}
	return renderDocs(docsBuf), codeHTML
}

// cleanCodeLines collapses runs of blank lines left behind when prose
// comments are lifted out, and drops orphaned blank lines immediately
// after `{` / `:` or immediately before `}`.
func cleanCodeLines(lines []string) []string {
	lines = trimBlankLines(lines)
	var collapsed []string
	for _, l := range lines {
		if strings.TrimSpace(l) == "" {
			if len(collapsed) == 0 || collapsed[len(collapsed)-1] == "" {
				continue
			}
			collapsed = append(collapsed, "")
		} else {
			collapsed = append(collapsed, l)
		}
	}
	var out []string
	for i, l := range collapsed {
		if l == "" {
			if len(out) > 0 {
				prev := stripTrailingComment(out[len(out)-1])
				if strings.HasSuffix(prev, "{") || strings.HasSuffix(prev, ":") {
					continue
				}
			}
			if i+1 < len(collapsed) {
				next := strings.TrimSpace(collapsed[i+1])
				if strings.HasPrefix(next, "}") {
					continue
				}
			}
		}
		out = append(out, l)
	}
	return out
}

func trimBlankLines(lines []string) []string {
	for len(lines) > 0 && strings.TrimSpace(lines[0]) == "" {
		lines = lines[1:]
	}
	for len(lines) > 0 && strings.TrimSpace(lines[len(lines)-1]) == "" {
		lines = lines[:len(lines)-1]
	}
	return lines
}

var (
	// backtickRE matches `inline code` spans in prose (applied after escaping).
	backtickRE   = regexp.MustCompile("`([^`]+)`")
	bulletItemRE = regexp.MustCompile(`^\s*([-*•]|\d{1,2}\.)\s+(.*)$`)
)

func formatInline(s string) string {
	esc := template.HTMLEscapeString(s)
	return backtickRE.ReplaceAllString(esc, "<code>$1</code>")
}

// renderDocs turns raw comment text into reflowed HTML blocks:
//   - consecutive plain lines are REFLOWED into one <p> (source hard
//     wraps become spaces, so the browser wraps cleanly to the column);
//   - "Go: ..." lines render as compact, soft-wrapping reference blocks;
//   - "- ..." / "1. ..." lines render as reflowed <ul>/<ol> lists;
//   - 2+-space indented tables/diagrams render in a soft-wrapping <pre>.
func renderDocs(lines []string) template.HTML {
	var b strings.Builder
	var para, pre, goRef, heading []string
	var listItems []string
	listOrdered := false
	listBaseIndent := 0

	flushPara := func() {
		if len(para) > 0 {
			b.WriteString("<p>" + formatInline(strings.Join(para, " ")) + "</p>")
			para = nil
		}
	}
	flushHeading := func() {
		if len(heading) > 0 {
			joined := strings.Join(heading, " ")
			if strings.HasPrefix(joined, "Go:") {
				rest := strings.TrimSpace(strings.TrimPrefix(joined, "Go:"))
				b.WriteString(`<pre class="doc-go">Go: ` + template.HTMLEscapeString(rest) + "</pre>")
			} else {
				b.WriteString(`<p class="doc-heading">` + formatInline(joined) + "</p>")
			}
			heading = nil
		}
	}
	flushGoRef := func() {
		if len(goRef) > 0 {
			b.WriteString(`<pre class="doc-go">` + template.HTMLEscapeString(strings.Join(goRef, "\n")) + "</pre>")
			goRef = nil
		}
	}
	flushList := func() {
		if len(listItems) > 0 {
			tag := "ul"
			if listOrdered {
				tag = "ol"
			}
			b.WriteString("<" + tag + ">")
			for _, item := range listItems {
				b.WriteString("<li>" + formatInline(item) + "</li>")
			}
			b.WriteString("</" + tag + ">")
			listItems = nil
		}
	}
	flushPre := func() {
		if len(pre) > 0 {
			minIndent := -1
			for _, p := range pre {
				if n := len(p) - len(strings.TrimLeft(p, " ")); minIndent < 0 || n < minIndent {
					minIndent = n
				}
			}
			for i := range pre {
				pre[i] = pre[i][minIndent:]
			}
			b.WriteString(`<pre class="doc-pre">` + template.HTMLEscapeString(strings.Join(pre, "\n")) + "</pre>")
			pre = nil
		}
	}
	flushAll := func() {
		flushHeading()
		flushPara()
		flushGoRef()
		flushList()
		flushPre()
	}

	for _, l := range lines {
		if l == "" || l == "\x00" {
			flushAll()
			continue
		}
		trimmedLine := strings.TrimSpace(l)
		if strings.HasPrefix(trimmedLine, "----") {
			flushPara()
			flushGoRef()
			flushList()
			flushPre()
			if clean := strings.TrimSpace(strings.Trim(trimmedLine, "-")); clean != "" {
				heading = append(heading, clean)
			}
			continue
		}
		flushHeading()

		leadSpaces := len(l) - len(strings.TrimLeft(l, " "))

		// Continuation of an active "Go:" reference snippet (indented 4+ spaces).
		if len(goRef) > 0 && leadSpaces >= 4 {
			goRef = append(goRef, "    "+strings.TrimSpace(l))
			continue
		}
		flushGoRef()

		if strings.HasPrefix(l, "Go:") {
			flushAll()
			rest := strings.TrimSpace(strings.TrimPrefix(l, "Go:"))
			goRef = append(goRef, "Go: "+rest)
			continue
		}

		if m := bulletItemRE.FindStringSubmatch(l); m != nil {
			ordered := m[1][len(m[1])-1] == '.'
			// Only start a new ordered list on "1." so wrapped years like
			// "1989. This file..." at column 0 never become <ol> items.
			if !ordered || len(listItems) > 0 || m[1] == "1." {
				flushPara()
				flushPre()
				if len(listItems) > 0 && ordered != listOrdered {
					flushList()
				}
				if len(listItems) == 0 {
					listOrdered = ordered
					listBaseIndent = leadSpaces
				}
				listItems = append(listItems, strings.TrimSpace(m[2]))
				continue
			}
		}
		if len(listItems) > 0 && leadSpaces > listBaseIndent {
			listItems[len(listItems)-1] += " " + strings.TrimSpace(l)
			continue
		}
		flushList()

		if leadSpaces >= 2 && !(strings.HasPrefix(trimmedLine, "(") && !strings.Contains(trimmedLine, "   ")) {
			flushPara()
			pre = append(pre, l)
			continue
		}

		flushPre()
		para = append(para, strings.TrimSpace(l))
	}
	flushAll()
	return template.HTML(b.String())
}

// ---------------------------------------------------------------- chroma

// WithClasses: emit <span class="kn"> etc. instead of inline styles —
// which is what lets us borrow gobyexample.com's own stylesheet.
var (
	cppLexer  = chroma.Coalesce(lexers.Get("cpp"))
	formatter = html.New(html.WithClasses(true))
)

func highlight(code string) template.HTML {
	if cppLexer == nil {
		log.Fatal("site: no cpp lexer in chroma") // cannot happen with lexers embedded
	}
	var b strings.Builder
	it, err := cppLexer.Tokenise(nil, code)
	if err != nil {
		return template.HTML("<pre class=\"chroma\">" + template.HTMLEscapeString(code) + "</pre>")
	}
	if err := formatter.Format(&b, styles.Get("default"), it); err != nil {
		return template.HTML("<pre class=\"chroma\">" + template.HTMLEscapeString(code) + "</pre>")
	}
	return template.HTML(b.String())
}

// ---------------------------------------------------------------- outputs

// runMu serializes every `make` invocation — startup generation AND Run
// button clicks. stateMu guards Topic.Output reads/updates across HTTP
// request goroutines.
var (
	runMu   sync.Mutex
	stateMu sync.RWMutex
)

// runTopic rebuilds and runs the example, returning combined output.
// The forced `clean` is load-bearing: this folder is shared with the
// author's Mac (Darwin/arm64), so a stale Mach-O binary — newer than
// its sources — sits here and make would happily EXECUTE it, failing
// with ENOEXEC (Linux dash then parses it as shell: "Syntax error:
// (" — the error that made this line necessary). Always build what
// you run; the cache below keeps this cheap after the first time.
func runTopic(name string) (string, error) {
	if !topicNames[name] {
		return "", fmt.Errorf("unknown topic %q", name)
	}
	runMu.Lock()
	defer runMu.Unlock()
	// CommandContext in its own process group: a wedged example (and any
	// child process make spawned) dies as a group with the timeout
	// instead of leaving an orphan holding pipes open.
	ctx, cancel := context.WithTimeout(context.Background(), makeTimeout)
	defer cancel()
	cmd := exec.CommandContext(ctx, "make", "-s", "-C", filepath.Join(*srcFlag, name), "clean", "test")
	cmd.SysProcAttr = &syscall.SysProcAttr{Setpgid: true}
	cmd.Cancel = func() error {
		return syscall.Kill(-cmd.Process.Pid, syscall.SIGKILL)
	}
	cmd.Stdin = nil // topics that need stdin pipe it themselves via the Makefile
	out, err := cmd.CombinedOutput()
	s := string(out)
	if err != nil {
		return s, fmt.Errorf("%v: %s", err, s)
	}
	return s, nil
}

// cachedOutput returns the program output for a topic, re-running the
// example when the cache is missing or older than topic sources.
// cacheFile names a cache entry per-machine: the shared folder means
// a Linux-captured output must never masquerade as fresh output on a
// Mac (or vice versa) — GOOS/GOARCH in the filename keeps them apart.
func cacheFile(name string) string {
	return filepath.Join(cacheDir(), fmt.Sprintf("%s.%s-%s.txt", name, runtime.GOOS, runtime.GOARCH))
}

func cachedOutput(t *Topic) string {
	os.MkdirAll(cacheDir(), 0o755)
	cf := cacheFile(t.Name)
	newest := time.Time{}
	for _, f := range []string{t.Name + ".cpp", "Makefile"} {
		if fi, err := os.Stat(filepath.Join(*srcFlag, t.Name, f)); err == nil && fi.ModTime().After(newest) {
			newest = fi.ModTime()
		}
	}
	if !*regenFlag {
		if fi, err := os.Stat(cf); err == nil && fi.ModTime().After(newest) {
			if b, err := os.ReadFile(cf); err == nil {
				return string(b)
			}
		}
	}
	out, err := runTopic(t.Name)
	if err != nil {
		out += fmt.Sprintf("\n[site] %v", err)
		log.Printf("site: %s: %v", t.Name, err)
		return out
	}
	os.WriteFile(cf, []byte(out), 0o644)
	return out
}

// ---------------------------------------------------------------- templates

//go:embed templates/index.html
var indexTmplText string

//go:embed templates/topic.html
var topicTmplText string

//go:embed style.css
var siteCSS string

var tmpl = template.Must(template.New("index").Funcs(template.FuncMap{
	// outLines wraps program output lines as chroma's "generic output"
	// spans so the pane matches gobyexample's shell styling exactly.
	"outLines": func(s string) template.HTML {
		trimmed := strings.TrimRight(s, "\n")
		if trimmed == "" {
			return ""
		}
		var b strings.Builder
		for _, l := range strings.Split(trimmed, "\n") {
			cls := "go"
			if strings.HasPrefix(l, "[site]") {
				cls = "err"
			}
			b.WriteString(`<span class="line"><span class="cl"><span class="` + cls + `">`)
			b.WriteString(template.HTMLEscapeString(l))
			b.WriteString("\n</span></span></span>")
		}
		return template.HTML(b.String())
	},
}).Parse(indexTmplText))

func init() {
	template.Must(tmpl.New("topic").Parse(topicTmplText))
}

// ---------------------------------------------------------------- server

var topicNames map[string]bool

func main() {
	flag.Parse()
	// Be forgiving about where we were launched from: prefer a directory
	// that actually holds README.md ("." then "..").
	if _, err := os.Stat(filepath.Join(*srcFlag, "README.md")); err != nil {
		if _, err := os.Stat(filepath.Join("..", "README.md")); err == nil {
			*srcFlag = ".."
		}
	}
	topics := readTopics()
	ln, err := net.Listen("tcp", *addrFlag)
	if err != nil {
		log.Fatal(err)
	}
	topicNames = map[string]bool{}
	for i := range topics {
		topicNames[topics[i].Name] = true
		topics[i].Output = cachedOutput(&topics[i])
		mfBytes, _ := os.ReadFile(filepath.Join(*srcFlag, topics[i].Name, "Makefile"))
		if strings.Contains(string(mfBytes), "--selftest") ||
			strings.Contains(topics[i].Output, "selftest") {
			topics[i].Interactive = true
		}
	}
	by := map[string]*Topic{}
	for i := range topics {
		by[topics[i].Name] = &topics[i]
	}

	mux := http.NewServeMux()
	mux.HandleFunc("/", func(w http.ResponseWriter, r *http.Request) {
		if r.URL.Path != "/" {
			http.NotFound(w, r)
			return
		}
		w.Header().Set("Content-Type", "text/html; charset=utf-8")
		tmpl.ExecuteTemplate(w, "index", map[string]any{"Topics": topics})
	})
	mux.HandleFunc("/t/{topic}", func(w http.ResponseWriter, r *http.Request) {
		t := by[r.PathValue("topic")]
		if t == nil {
			http.NotFound(w, r)
			return
		}
		src, err := os.ReadFile(filepath.Join(*srcFlag, t.Name, t.Name+".cpp"))
		if err != nil {
			http.Error(w, err.Error(), 500)
			return
		}
		stateMu.RLock()
		view := *t // value copy: never mutate shared Topic across concurrent requests
		stateMu.RUnlock()
		view.Docs, view.Code = parseTopic(string(src)) // re-parsed per request
		w.Header().Set("Content-Type", "text/html; charset=utf-8")
		tmpl.ExecuteTemplate(w, "topic", &view)
	})
	mux.HandleFunc("/api/run/{topic}", func(w http.ResponseWriter, r *http.Request) {
		name := r.PathValue("topic")
		t := by[name]
		if t == nil {
			http.NotFound(w, r)
			return
		}
		out, err := runTopic(name)
		if err != nil {
			out += "\n[site] " + err.Error()
		} else {
			os.WriteFile(cacheFile(name), []byte(out), 0o644)
		}
		stateMu.Lock()
		t.Output = out
		stateMu.Unlock()
		w.Header().Set("Content-Type", "text/plain; charset=utf-8")
		fmt.Fprint(w, out)
	})
	mux.HandleFunc("/site.css", func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Content-Type", "text/css; charset=utf-8")
		fmt.Fprint(w, siteCSS)
	})

	log.Printf("cpp-by-example site: http://%s/ (%d topics)", *addrFlag, len(topics))
	log.Fatal(http.Serve(ln, mux))
}
