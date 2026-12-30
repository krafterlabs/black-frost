#!/bin/sh
set -eu
cd "$(git rev-parse --show-toplevel)"

need() {
    command -v "$1" >/dev/null 2>&1 || {
        echo "missing $1. Install: brew install $2" >&2
        exit 1
    }
}
sources() {
    git ls-files -co --exclude-standard -- '*.h' '*.cpp' ':!vendor' |
        while IFS= read -r file; do [ ! -f "$file" ] || printf '%s\n' "$file"; done
}

format=$( (command -v xcrun >/dev/null 2>&1 && xcrun --find clang-format) || command -v clang-format || echo clang-format)
if [ "${1:-}" = format ]; then
    sources | tr '\n' '\0' | xargs -0 "$format" -i
    black --quiet -l 120 bfrost tools tests/tooling
    shfmt -w -i 4 .githooks/* tools/*.sh
    exit 0
fi

tidy=$(command -v clang-tidy || echo /opt/homebrew/opt/llvm/bin/clang-tidy)
[ -x "$tidy" ] || tidy=/usr/local/opt/llvm/bin/clang-tidy
need "$tidy" llvm
analyse() {
    xargs -P 8 -I '{}' "$tidy" --quiet "$@" '{}'
}

if [ "${1:-}" = web ]; then
    need em-config emscripten
    mkdir -p bin-int/web-lint
    sed 's/ -msse2//' bin-int/Debug-web-wasm32/compile_commands.json >bin-int/web-lint/compile_commands.json
    sources | grep '/web/.*[.]cpp$' | analyse -p bin-int/web-lint \
        --extra-arg=--target=wasm32-unknown-emscripten "--extra-arg=--sysroot=$(em-config CACHE)/sysroot"
    echo "static analysis, web: clean"
    exit 0
fi

need "$format" clang-format
sources | xargs "$format" --dry-run -Werror
echo "format: clean"

need shellcheck shellcheck
shellcheck .githooks/* tools/*.sh
need actionlint actionlint
actionlint
need shfmt shfmt
shfmt -d -i 4 .githooks/* tools/*.sh
need black black
black --quiet --check -l 120 bfrost tools tests/tooling
echo "scripts and workflows: clean"

sdk=""
command -v xcrun >/dev/null 2>&1 && sdk="--extra-arg=-isysroot$(xcrun --show-sdk-path)"
sources | grep '[.]cpp$' | grep -v -e '/canary' -e '/web/' -e '^games/' -e '^samples/' -e '/tooling/' | analyse -p "bin-int/Debug-macos-$(uname -m)" ${sdk:+"$sdk"}
sources | grep '[.]cpp$' | grep '/tooling/' | analyse -p bin-int/tooling/debug ${sdk:+"$sdk"}
echo "static analysis: clean"
