#!/usr/bin/env bash
# -----------------------------------------------------------------------------
# smoke.sh: quick build + parse validation for adl2flowchart.
#
# Purpose
#   After touching the scanner / parser / AST this script rebuilds `adl2flowchart`
#   and then tries to parse every .adl file in examples/tutorials and
#   examples/cl_examples.  A file counts as "passing" if `adl2flowchart` exits 0
#   and writes a non-empty ast.dot.
#
# Usage
#   tests/smoke.sh            # build + parse tutorials + cl_examples
#   tests/smoke.sh quick      # skip cl_examples (parse tutorials only)
#
# Requires
#   flex, bison, clang++ (or g++), GNU make.  No Graphviz needed -- we
#   only verify the parser produces a dot file; we don't render it.
# -----------------------------------------------------------------------------
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ADL_DIR="$ROOT/adl"
EXE="$ADL_DIR/adl2flowchart"

mode="${1:-full}"

say() { printf '\033[1;36m[smoke]\033[0m %s\n' "$*"; }
warn() { printf '\033[1;33m[smoke]\033[0m %s\n' "$*" >&2; }
fail() { printf '\033[1;31m[smoke]\033[0m %s\n' "$*" >&2; }

# 1. Toolchain check -----------------------------------------------------------
for tool in flex bison; do
  if ! command -v "$tool" >/dev/null 2>&1; then
    fail "'$tool' not found on PATH; install it before running smoke.sh"
    exit 2
  fi
done

# 2. Clean + build -------------------------------------------------------------
say "Building adl2flowchart (flex + bison + clang++)..."
(cd "$ADL_DIR" && make clean >/dev/null 2>&1 || true)
(cd "$ADL_DIR" && make)

if [[ ! -x "$EXE" ]]; then
  fail "Build finished but adl2flowchart is missing at $EXE"
  exit 3
fi
say "Build OK"

# 3. Parse the examples --------------------------------------------------------
# adl2flowchart writes ast.dot / fc.dot to the cwd from which it's invoked.  We
# run it from a per-file temp directory so one failure doesn't clobber
# another's output.
declare -a files=()
while IFS= read -r f; do files+=("$f"); done < <(
  find "$ROOT/examples/tutorials" -maxdepth 1 -name '*.adl' | sort
)

if [[ "$mode" != "quick" ]]; then
  while IFS= read -r f; do files+=("$f"); done < <(
    find "$ROOT/examples/cl_examples" -maxdepth 1 -name '*.adl' 2>/dev/null | sort
  )
fi

pass=0; fail_count=0; skipped=0
failed_files=()

for f in "${files[@]}"; do
  name="$(basename "$f")"
  work="$(mktemp -d)"
  if "$EXE" "$f" >"$work/out.log" 2>&1; then
    if [[ -s "$work/ast.dot" ]]; then
      printf '  %-55s OK\n' "$name"
      pass=$((pass+1))
    else
      printf '  %-55s NO ast.dot\n' "$name"
      failed_files+=("$name")
      fail_count=$((fail_count+1))
    fi
  else
    printf '  %-55s PARSE FAIL\n' "$name"
    failed_files+=("$name (see $work/out.log)")
    fail_count=$((fail_count+1))
  fi
done

echo
say "Summary: $pass passed, $fail_count failed, $skipped skipped"
if ((fail_count > 0)); then
  warn "Failed files:"
  for f in "${failed_files[@]}"; do echo "  - $f"; done
  exit 1
fi
