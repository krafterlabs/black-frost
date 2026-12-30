#!/bin/sh
set -eu
cd "$(git rev-parse --show-toplevel)"
if command -v xcrun >/dev/null 2>&1; then
    format=$(xcrun --find clang-format)
else
    format=$(command -v clang-format)
fi
git ls-files -co --exclude-standard -z -- '*.h' '*.cpp' ':!vendor' | xargs -0 sh -c 'for file; do [ ! -f "$file" ] || printf "%s\0" "$file"; done' sh |
    xargs -0 "$format" -i
black --quiet -l 120 bfrost tools tests/tooling
shfmt -w -i 4 .githooks/* tools/*.sh
