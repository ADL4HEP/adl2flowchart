# adl2flowchart

`adl2flowchart` is a parser and flowchart generator for the Analysis
Description Language (ADL) — a domain-specific language used in high-energy
physics to describe collider analyses (object definitions, event selections,
regions, histograms, ...) in a framework-agnostic way.

Given an ADL file, `adl2flowchart` produces two Graphviz dot files:

  * `ast.dot` — the raw abstract syntax tree, useful for debugging the parser
    or understanding how a construct was interpreted.
  * `fc.dot`  — a readable flowchart of the analysis: objects feed into
    regions, regions inherit from other regions, composites draw from their
    bindings, and so on.

Both can be rendered to PDF (or SVG / PNG) with `dot`.

## Dependencies

`flex`, `bison`, a C++17-capable compiler (`clang++` or `g++`), GNU `make`,
and — for rendering — `graphviz`.

On Debian / Ubuntu:

```bash
apt install flex bison graphviz make g++
```

On macOS (Homebrew):

```bash
brew install flex bison graphviz make
```

The parser itself does not need Graphviz; it is only required if you want
to render the dot files.

## Build

From the repository root:

```bash
make
```

This runs `flex` on `adl/scanner.l`, `bison` on `adl/parser.y`, compiles the
C++ sources, and produces the `adl2flowchart` executable both in `adl/` and
(copied) at the repo root.

If you've pulled new commits or the source tree was copied from elsewhere,
always run a clean rebuild — file mtimes can fool `make` into thinking the
generated `Scanner.cpp` / `Parser.cpp` are still current:

```bash
make clean && make
```

## Usage

```bash
./adl2flowchart path/to/analysis.adl
```

On success, two files are written to the current directory:

  * `ast.dot` — abstract syntax tree
  * `fc.dot`  — analysis flowchart

Render them with Graphviz:

```bash
dot -Tpdf ast.dot -o ast.pdf
dot -Tpdf fc.dot  -o fc.pdf
```

`dot` also accepts `-Tsvg`, `-Tpng`, etc.

## Examples

The `examples/` directory contains a large collection of real and synthetic
ADL files:

  * `examples/tutorials/` — thirteen step-by-step tutorials (`ex00` ...
    `ex13`) covering info blocks, object definitions, selections,
    histograms, functions, bins, sorting, tables, weights, counts, and
    composite objects.
  * `examples/Examples/` and `examples/cl_examples/` — published CMS and
    ATLAS analyses encoded in ADL (SUS, EXO, etc.), useful as realistic
    regression inputs.
  * `examples/small_samples/` — minimal snippets that exercise a single
    construct.
  * `examples/ATLAS/`, `examples/CMS/` — experiment-specific subsets.

A good starting point is `examples/tutorials/ex00_helloworld.adl` and, for
the recent extensions, `examples/tutorials/ex13_composite.adl`.

## Testing

A smoke-test script lives at `tests/smoke.sh`. It rebuilds the binary from
scratch and then parses every `.adl` file under `examples/tutorials/` and
`examples/cl_examples/`, reporting pass / fail per file:

```bash
tests/smoke.sh            # build + parse tutorials and cl_examples
tests/smoke.sh quick      # parse tutorials only (skip cl_examples)
```

A file counts as passing if `adl2flowchart` exits 0 and writes a non-empty
`ast.dot`. Graphviz is not required for the smoke test — only that the
parser runs to completion.

## Supported ADL constructs

The formal ADL syntax is described in the [learn-adl](https://github.com/ADL4HEP/learn-adl) repository.

The parser accepts the ADL core (info, object, region, trigger, histo,
define, weight, table) plus a number of extensions used by recent CMS NPS
analyses:

  * **Composite blocks** — `composite <name>` bodies that build candidate
    tuples from one or more collections via a combinator (`disjoint`,
    `cartesian`, `union`) with named bindings that can be referenced in
    the body. A derived candidate can be declared with
    `object <name> = <expr>` or `candidate <name> = <expr>`.
  * **Region inheritance** — a region that begins with `take <other-region>`
    inherits every criterion from the named parent region. Multiple
    `take` lines stack.
  * **Composite member access** — `composite->member` (aliased to
    `composite.member` at the scanner level) reaches a composite's bindings
    or derived candidates. Bracket access composes with it, e.g.
    `mass(dilepton->ll[0])`.
  * **Take combinators** — `take union(a, b, c, ...)` with arbitrary arity
    and `take sort(coll, expr, ascend|descend)` for ordered-take of a
    collection.
  * **Slice / index forms in `take`** — `take coll[i]`, `take coll[i:j]`,
    `take coll[i:]`, `take coll[:j]`.
  * **Bins and sort** — `bins <var> e0 e1 e2 ...` inside a region, and
    `sort <expr> ascend|descend` as a criterion.
  * **Permissive info metadata** — info-block values pass through as an
    untyped token stream, so URLs (`hepdata https://...`), dotted version
    strings, hyphenated IDs (`id NPS-25-009+NPS-25-010`), English-word
    keywords in titles (`b jets and tau leptons`), and parens in titles
    (`Boosted H(125)`) are all accepted without requiring quotes.
  * **Mid-chain parentheses in boolean expressions** —
    `select A or (B and C) and D`.
  * **Declaration names with a trailing `_<digits>` suffix** — regions /
    objects / composites named `SR3L_1`, `SR_bjet_2`, ... The expression
    side still treats `coll_<index>` as the legacy slice form, so
    `goodJets_1`, `METLV_0` and friends keep working.

## NanoAOD conveniences

`adl/ext_objs.txt` lists leaf collections treated as pre-declared (i.e. they
don't need an explicit `object` block). In addition to the Delphes-style
names (`Electron`, `Muon`, `Jet`, `MissingET`, ...), the file ships with the
full NanoAODv9 MET family: `MET`, `PFMET`, `PuppiMET`, `CaloMET`, `GenMET`,
`RawMET`, `RawPuppiMET`, `ChsMET`, `TkMET`, `DeepMETResolutionTune`,
`DeepMETResponseTune`. Add your own experiment-specific leaves here if
needed — the file is read at runtime, so no rebuild is required.

## Repository layout

```
adl/                  Scanner / parser / AST / driver C++ source
  scanner.l             flex scanner (token definitions)
  parser.y              bison grammar (productions + semantic actions)
  ast.hpp               AST node classes (Expr, VarNode, FunctionNode, ...)
  driver.cpp,h          symbol-table passes, ext_objs loader
  semantic_checks.*     declare-before-use, type checks, dot-file printers
  ext_objs.txt          implicit leaf-collection whitelist
  Makefile              build rules (flex + bison + clang++/g++)
examples/             ADL sample files (tutorials, published analyses)
tests/                Smoke test + feature-branch commit script
Makefile              Top-level convenience wrapper
```

## Troubleshooting

**Parse failed after a tree copy or branch switch.** `make` can be fooled
by equal mtimes on `Scanner.cpp` / `Parser.cpp` and skip regenerating them
from the `.l` / `.y` sources. Run `make clean && make` (or
`touch adl/scanner.l adl/parser.y && make`).

**`ERROR: VAR X IS NOT DECLARED`** for a leaf collection that should be
implicit. Add the name to `adl/ext_objs.txt` and re-run — no rebuild
needed, the file is consulted at runtime.

**`ERROR: line <N> : syntax error`** with a surprisingly high `<N>`. The
number reported is an internal AST node counter, not the source line.
Check the "Last token was ..." message and the last construct printed
before the error to locate the real position.
