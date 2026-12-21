![The rkanary mark: a canary in flight, its wings traced with data-flow
paths](https://raw.githubusercontent.com/rootcoder007/rkanary/main/.github/assets/rkanary.png)

![rkanary: semantic code
analysis](https://raw.githubusercontent.com/rootcoder007/rkanary/main/.github/assets/wordmark-light.png)

[![R-CMD-check](https://github.com/rootcoder007/rkanary/actions/workflows/R-CMD-check.yaml/badge.svg?branch=main)](https://github.com/rootcoder007/rkanary/actions/workflows/R-CMD-check.yaml)
[![lint](https://github.com/rootcoder007/rkanary/actions/workflows/lint.yaml/badge.svg?branch=main)](https://github.com/rootcoder007/rkanary/actions/workflows/lint.yaml)
[![self-scan](https://github.com/rootcoder007/rkanary/actions/workflows/self-scan.yaml/badge.svg?branch=main)](https://github.com/rootcoder007/rkanary/actions/workflows/self-scan.yaml)
[![R
4.1+](https://img.shields.io/badge/R-4.1%2B-276DC3)](https://rootcoder007.github.io/rkanary/DESCRIPTION)
[![r-universe](https://rootcoder007.r-universe.dev/badges/rkanary)](https://rootcoder007.r-universe.dev/rkanary)
[![Docs](https://img.shields.io/badge/docs-rootcoder007.github.io%2Frkanary-276DC3)](https://rootcoder007.github.io/rkanary/)

rkanary parses R into a positioned syntax tree, follows untrusted input
to the calls that would misuse it, and reports what it finds as SARIF
2.1.0 for GitHub code scanning, as a GitLab SAST report, or as workflow
annotations.

It reads R, R Markdown, Quarto and Sweave, and the C and C++ of a
package’s `src/` and `inst/include/` in the same pass. Beyond R it
checks Python, C, C++, JavaScript, TypeScript, Java, PHP, Go, Bash,
Rust, HTML, Dockerfiles and YAML through vendored tree-sitter grammars,
and C#, Ruby, Verilog/SystemVerilog, VHDL, Kotlin, Perl, SQL, XML,
web-server and other configuration files through a comment and string
lexer. It needs nothing beyond base R and a C compiler at install time.

## R has no CodeQL, and what rkanary does about it

CodeQL, GitHub’s code scanner, does not read R. rkanary is the
CodeQL-shaped layer the ecosystem is missing: facts extracted from real
R syntax, rules mapped to CWE, and a report every CI system already
knows how to read. It is not a reimplementation of CodeQL’s query
language, and it does not pretend to be one.

The rules are data in `inst/rules/*.dcf`, each mapped to one or more
CWEs, with a bad and a good example that the test suite runs.
[`rkanary_cwe()`](https://rootcoder007.github.io/rkanary/reference/rkanary_cwe.md)
reports, for every weakness in MITRE’s CWE research view, which rules
detect it or, for the few no code check can decide, the question a
person has to answer.

The catalogue is data, not prose:
[`rkanary_rules()`](https://rootcoder007.github.io/rkanary/reference/rkanary_rules.md)
returns every rule with its CWE, severity and description, `docs/rules/`
explains each one, and
[docs/CWE-COVERAGE.md](https://rootcoder007.github.io/rkanary/docs/CWE-COVERAGE.md)
is the coverage ledger. The table is deliberately not duplicated here.

## Coverage

rkanary has 768 rules. Of the 956 weaknesses in MITRE’s CWE research
view, 950 are reported by at least one rule, 6 are checklist items that
a scan lists as needing confirmation, and 0 are not covered.

Parsers: tree-sitter for `r`, `python`, `c`, `cpp`, `javascript`,
`typescript`, `java`, `php`, `go`, `bash`, `rust`, `html`, `dockerfile`,
`yaml`; a comment and string lexer for `csharp`, `ruby`, `verilog`,
`vhdl`, `kotlin`, `perl`, `sql`, `xml`, `nginx`, `apache`, `ini`,
`properties`, `toml`, `json`, `systemd`, `make`, `text`, `dcf`, `swift`,
`scala`, `hcl`, `groovy`, `lua`, `markdown`.

| Rule file | Rules | High precision | Medium | Low | Languages |
|----|----|----|----|----|----|
| `both` | 27 | 11 | 16 | 0 | `c`, `cpp`, `python`, `r` |
| `builtin` | 26 | 15 | 11 | 0 | `c`, `go`, `java`, `javascript`, `php`, `python`, `r`, `typescript` |
| `c` | 174 | 44 | 96 | 34 | `bash`, `c`, `cpp`, `csharp`, `go`, `java`, `javascript`, `make`, `nginx`, `php`, `properties`, `python`, `r`, `rust`, `typescript` |
| `config` | 41 | 18 | 16 | 7 | `*`, `apache`, `bash`, `c`, `cpp`, `csharp`, `dockerfile`, `html`, `ini`, `java`, `javascript`, `json`, `kotlin`, `markdown`, `nginx`, `php`, `properties`, `python`, `r`, `repo`, `sql`, `text`, `typescript`, `xml`, `yaml` |
| `hw` | 85 | 4 | 37 | 44 | `bash`, `c`, `cpp`, `dockerfile`, `go`, `groovy`, `java`, `javascript`, `make`, `python`, `r`, `rust`, `text`, `typescript`, `verilog`, `vhdl`, `yaml` |
| `java` | 53 | 28 | 18 | 7 | `c`, `cpp`, `csharp`, `java`, `javascript`, `kotlin`, `php`, `python`, `r`, `typescript` |
| `misc` | 29 | 12 | 10 | 7 | `bash`, `cpp`, `csharp`, `dockerfile`, `go`, `ini`, `java`, `perl`, `php`, `python`, `r`, `ruby`, `sql`, `text`, `xml`, `yaml` |
| `r` | 263 | 43 | 138 | 82 | `*`, `apache`, `bash`, `c`, `cpp`, `csharp`, `dcf`, `dockerfile`, `go`, `html`, `ini`, `java`, `javascript`, `json`, `nginx`, `php`, `properties`, `python`, `r`, `repo`, `sql`, `systemd`, `toml`, `typescript`, `xml`, `yaml` |
| `repo` | 19 | 7 | 3 | 9 | `*`, `bash`, `c`, `cpp`, `csharp`, `dcf`, `go`, `java`, `javascript`, `json`, `make`, `markdown`, `nginx`, `php`, `python`, `r`, `repo`, `rust`, `text`, `toml`, `typescript`, `xml` |
| `web` | 37 | 4 | 19 | 14 | `bash`, `c`, `cpp`, `dockerfile`, `go`, `ini`, `java`, `javascript`, `json`, `php`, `properties`, `python`, `r`, `ruby`, `text`, `typescript`, `xml`, `yaml` |
| `xfile` | 14 | 5 | 1 | 8 | `repo` |

72 of them are code-quality rules (complexity, style, documentation,
design); they run only with `rkanary_scan(quality = TRUE)` or
`rkanary scan --quality`, or when named in `include`.

Precision is the rule’s own estimate: a `low` rule is a heuristic that
will report some correct code and miss some defects.

## Usages

- **See R findings in GitHub’s Security tab.** The composite action in
  this repository scans on every push and uploads SARIF, so findings
  appear beside CodeQL’s for the other languages ([GitHub
  Actions](#github-actions)).
- **Fail a build only on what matters.** `scan . --min-level error`
  exits 1 only for errors; the exit status is `0` for a clean scan, `1`
  when anything is reported and `2` for a usage error, so a CI step
  needs no wrapper.
- **Trace a finding back to its cause.** `rkanary slice R/run.R:42`
  returns the statements that reach line 42, the `if` conditions and
  loop headers that guard it included.
- **Check dependencies for known vulnerabilities.** `rkanary sca .`
  reads `DESCRIPTION` constraints, `renv.lock`, and Python pins
  (`requirements.txt`, `poetry.lock`, `uv.lock`, `Pipfile.lock`), and
  looks each package up in OSV with its own ecosystem.
- **Search code without writing a rule.**
  [`rkanary_facts()`](https://rootcoder007.github.io/rkanary/reference/rkanary_facts.md)
  and
  [`rkanary_query()`](https://rootcoder007.github.io/rkanary/reference/rkanary_query.md)
  give the parsed calls, assignments, functions and symbols as a table.
- **Scan Rcpp and C/C++ with the R.** One pass covers the R sources and
  the package’s compiled code.
- **Report to GitLab, or gate commits.** `--format gitlab` writes a SAST
  report; a pre-commit hook scans the files a commit touches.

## Requirements

|  |  |
|----|----|
| **R** | 4.1 or later, on any system R runs on. |
| **Compiling** | A C compiler and `make` (`Rtools` on Windows). The tree-sitter runtime and the thirteen vendored grammars under `src/ts` are built during the install, which is most of its minute. |
| **Dependencies** | `stats` and `utils` only, both of which ship with R. `jsonlite` (suggested) is needed only for `sca`. |
| **Network** | None, except `sca`, which queries the OSV database. |

## Install

rkanary is not on CRAN. It is on r-universe, which builds it for each
release and for every push to the branch:

``` r

install.packages("rkanary", repos = c("https://rootcoder007.r-universe.dev",
                                      "https://cloud.r-project.org"))
```

From GitHub, where `@main` is the branch and a tag is a release:

``` r

install.packages("remotes")
remotes::install_github("rootcoder007/rkanary")          # the branch
remotes::install_github("rootcoder007/rkanary@v0.0.1")   # a tagged version
```

The install compiles the vendored grammars, so it needs a C toolchain
and takes about a minute; afterwards
[`rkanary::rkanary_scan()`](https://rootcoder007.github.io/rkanary/reference/rkanary_scan.md)
works with no network access.

From a checkout:

``` r

install.packages(".", repos = NULL, type = "source")
```

## Use it

``` sh
# whole package
Rscript -e 'rkanary::rkanary_main()' scan .

# one file, SARIF on stdout
Rscript -e 'rkanary::rkanary_main()' scan R/run.R --format sarif

# fail the build on errors only
Rscript -e 'rkanary::rkanary_main()' scan . --min-level error

# machine report
Rscript -e 'rkanary::rkanary_main()' scan . --format json --output rkanary.json
```

Slice a finding back to the statements that produce it:

``` sh
Rscript -e 'rkanary::rkanary_main()' slice R/run.R:42
```

Known CVEs in declared dependencies (opt-in, OSV; R and Python
lockfiles):

``` sh
Rscript -e 'rkanary::rkanary_main()' sca .
```

From R:

``` r

result <- rkanary_scan(".")
result                        # findings by file and line
rkanary_slice("R/run.R", 42)  # statements that reach line 42, and what guards it
as.data.frame(result)         # the findings as a data frame
rkanary_sarif(result)         # the SARIF document
rkanary_gitlab(result)        # the GitLab SAST document
rkanary_sca(".")              # package, version, OSV id, summary, severity, fixed
rkanary_query("R/run.R", type = "call", name = "system")  # calls to system() in a file
```

## GitHub Actions

The composite action installs R and rkanary and writes the SARIF file:

``` yaml
name: rkanary
on: [push, pull_request]

permissions:
  contents: read
  security-events: write

jobs:
  scan:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - uses: rootcoder007/rkanary@main
        with:
          path: .
          sarif-file: rkanary.sarif
      - uses: github/codeql-action/upload-sarif@v3
        with:
          sarif_file: rkanary.sarif
```

`@main` follows the default branch; pin a release tag or a commit SHA
for a fixed version.

## GitLab

``` yaml
rkanary:
  image: r-base:4.5.3
  script:
    - Rscript -e 'install.packages("remotes"); remotes::install_github("rootcoder007/rkanary")'
    - Rscript -e 'rkanary::rkanary_main()' scan . --format gitlab --output gl-sast-report.json --exit-zero
  artifacts:
    reports:
      sast: gl-sast-report.json
```

## pre-commit

``` yaml
repos:
  - repo: https://github.com/rootcoder007/rkanary
    rev: main  # or a commit SHA
    hooks:
      - id: rkanary
```

The hook runs the rkanary installed on the machine (`language: system`),
so install it first.

## Suppress a finding

``` r

# rkanary: ignore RC1004
read.csv(user_path)

read.csv(user_path) # rkanary: ignore

# rkanary: ignore-file
```

A standalone comment clears the next line; a trailing comment clears its
own line. Name rule ids to suppress only those rules. Prefer a sanitizer
([`shQuote()`](https://rdrr.io/r/base/shQuote.html),
[`basename()`](https://rdrr.io/r/base/basename.html),
`DBI::dbQuoteString()`) over a suppression; the analyser understands all
three.

## Limits

Measured results on 60 CRAN packages and on the R security advisories,
including what it misses, are in
[docs/precision.md](https://rootcoder007.github.io/rkanary/docs/precision.md).

- R taint follows the control flow of each scope: `x <- value` replaces
  what `x` held, and the branches of an `if` and the passes of a loop
  are joined. It does not evaluate conditions, so a branch that can
  never run still counts, and an assignment inside a call argument or
  into an element (`x[i] <- v`) only ever adds taint. There is no
  points-to analysis.

- Inter-procedural calls are followed through functions defined in the
  scanned package, with a depth cap of ten and a recursion guard. A call
  into an exported Rcpp function (`// [[Rcpp::export]]`) is followed
  into its C++ body, one function deep, to the command-execution calls
  ([`system()`](https://rdrr.io/r/base/system.html), `popen()`, the
  `exec*()` family) its parameters reach; other calls into compiled
  code, and calls into another package, return no taint.

- Sources are modelled, not discovered:
  [`commandArgs()`](https://rdrr.io/r/base/commandArgs.html),
  [`Sys.getenv()`](https://rdrr.io/r/base/Sys.getenv.html),
  [`readline()`](https://rdrr.io/r/base/readline.html),
  [`scan()`](https://rdrr.io/r/base/scan.html),
  [`menu()`](https://rdrr.io/r/utils/menu.html),
  [`file.choose()`](https://rdrr.io/r/base/file.choose.html),
  `readLines("stdin")`, and Shiny/Plumber request objects. Add a rule
  pack if your input layer is different.

- Outside the R taint engine, most rules are patterns over one file with
  comments (and, where the rule says so, string contents) blanked;
  `flow` rules follow assignments line by line within a file. They do
  not see types, aliases or calls into other files. Rules marked `low`
  precision are heuristics: expect false positives and misses.

- Whole-repository rules (include cycles, undocumented environment
  variables, `.Call` arity) compare names across files; they do not
  resolve modules the way a compiler does.

- `vulnerable-dependency` and `unmaintained-dependency` match a short
  built-in list; the check against OSV advisories is
  [`rkanary_sca()`](https://rootcoder007.github.io/rkanary/reference/rkanary_sca.md),
  which needs the network.

- Hardware rules read Verilog/SystemVerilog and VHDL by signal names
  (`lock`, `key`, `dbg_en`); they cannot know what a signal means in
  your design.

## Lifecycle

rkanary is at version 0.0.1. The rule identifiers, the SARIF output and
the
[`rkanary_scan()`](https://rootcoder007.github.io/rkanary/reference/rkanary_scan.md)
interface are meant to stay stable, and new rules are additive. A
breaking change gets a minor version bump and a
[NEWS.md](https://rootcoder007.github.io/rkanary/NEWS.md) entry.

## Compared with

FlowR is a deeper dataflow framework: it has a full dataflow graph, a
call graph, program slicing, a signature database and IDE integrations.
Its linter ships 22+ rules, five of them tagged security, and can emit
SARIF. rkanary is not ahead on dataflow depth. It is ahead on security
semantics (CWE-mapped sources, sanitizers and sinks across R and C/C++),
on having no Node or Java dependency, on one-command CI packaging
(SARIF, GitLab SAST, pre-commit, exit codes), and on scanning Rcpp and
C/C++ in the same pass.

Semgrep lists R as experimental. Its R support is pattern matching, it
ships no R security rules, and it knows nothing about Shiny, Plumber,
DBI or Rcpp. C/C++ is generally available in the paid engine with
interfile dataflow; the community edition is single-function. rkanary
fills the R and Rcpp gap with a zero-dependency R package and covers
C/C++ in the same pass.

Where rkanary is behind: language breadth (Semgrep), dataflow depth and
slicing maturity (FlowR), and their years of test corpus.

## Dependency surface

The runtime dependency surface is `stats` and `utils`, with no
`Remotes`, and the test suite fails if `Imports` grows. That is
deliberate: a tool that pins a transitive dependency can hold a CVE open
upstream, which is the `mcp`/`wcmatch` class of Dependabot alert.
`jsonlite` is suggested only for the optional OSV check; tests and docs
use the other suggested packages.

## Benchmarks and tests

- `tests/testthat`: the test suite, run by R CMD check on every push.
- The self-scan workflow runs rkanary on its own source on every push.
- `bench/bench.R`: scan times.

``` sh
Rscript -e 'testthat::test_local()'
Rscript -e 'lintr::lint_package()'
R CMD build . && R CMD check --as-cran rkanary_*.tar.gz
```

## Repository

| Folder | Contents |
|----|----|
| `R/` | the parser, the extractors, the taint engine, the rules and the reports |
| `tests/` | the test suite |
| `docs/` | one page per rule (`docs/rules/`) and the CWE coverage ledger |
| `bench/` | benchmarks |
| `action.yml`, `.pre-commit-hooks.yaml` | the GitHub Action and the pre-commit hook |
| `.github/workflows/` | CI: R CMD check, lint, coverage, goodpractice, srr, the self-scan, pkgdown |

How the code is laid out, how rules are written and what a pull request
needs:
[.github/CONTRIBUTING.md](https://rootcoder007.github.io/rkanary/CONTRIBUTING.md).

Documentation: <https://rootcoder007.github.io/rkanary/>

## Citing rkanary

`citation("rkanary")` gives the reference, from the package’s
DESCRIPTION.

## Licence

GPL-3.0-or-later; the full text is in
[LICENSE.md](https://rootcoder007.github.io/rkanary/LICENSE.md). The
vendored tree-sitter runtime and grammars keep their own licences,
listed in
[inst/COPYRIGHTS](https://rootcoder007.github.io/rkanary/inst/COPYRIGHTS).
Issues and rule proposals:
<https://github.com/rootcoder007/rkanary/issues>.
