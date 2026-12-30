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
	Title            string // display name, e.g. "Strings And Runes"
	Segments         []Segment
	Output           string
	Interactive      bool // true when the example runs a server / signal demo
	Prev, Next       *Topic
	HasPrev, HasNext bool
}

// Segment is one prose+code row: a run of // comment lines becomes
// Docs (a slice of paragraphs), a run of code lines becomes Code
// (chroma-highlighted HTML).
type Segment struct {
	Docs []string      // paragraphs of prose (HTML-escaped by template)
	Code template.HTML // chroma output; empty for docs-only segments
}

var (
	// README table rows look like: | [arrays](https://…) | [Arrays](Arrays/) | …
	readmeDirRE = regexp.MustCompile(`\]\(([A-Za-z][A-Za-z0-9]*)/\)`)
	// CamelCase → words: insert space at lower/digit→upper boundaries.
	camelRE = regexp.MustCompile(`([a-z0-9])([A-Z])`)
)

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
			Title: strings.ReplaceAll(camelRE.ReplaceAllString(name, "$1 $2"), "Cpp", "C++"),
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

// splitSegments implements the gobyexample content model on C++:
// consecutive `//` lines are the prose (comment runs), everything else
// is highlighted code. Inline trailing comments stay in the code run —
// chroma styles them for free.
func splitSegments(src string) []Segment {
	lines := strings.Split(src, "\n")
	var segs []Segment
	var docsBuf, codeBuf []string

	flush := func() {
		docsJoined := strings.Join(docsBuf, "\n")
		code := trimBlankLines(codeBuf)
		if docsJoined != "" || len(code) > 0 {
			var s Segment
			for _, para := range strings.Split(strings.TrimSpace(docsJoined), "\n\n") {
				if p := strings.TrimSpace(para); p != "" {
					s.Docs = append(s.Docs, p)
				}
			}
			if len(code) > 0 {
				s.Code = highlight(strings.Join(code, "\n"))
			}
			segs = append(segs, s)
		}
		docsBuf, codeBuf = nil, nil
	}

	for _, l := range lines {
		if strings.HasPrefix(strings.TrimSpace(l), "//") {
			if len(codeBuf) > 0 {
				flush()
			}
			docsBuf = append(docsBuf, strings.TrimPrefix(strings.TrimPrefix(strings.TrimSpace(l), "//"), " "))
		} else {
			if len(docsBuf) > 0 {
				flush()
			}
			if strings.TrimSpace(l) != "" || len(codeBuf) > 0 { // drop leading blanks only
				codeBuf = append(codeBuf, strings.TrimRight(l, " \t"))
			}
		}
	}
	flush()
	return segs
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
		topics[i].Segments = nil // filled per request on a local copy (below)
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
		view.Segments = splitSegments(string(src)) // re-parsed per request: edit a .cpp, reload, it's new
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
