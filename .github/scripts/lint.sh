#!/bin/sh
set -eu
cd "$(git rev-parse --show-toplevel)"
sources() {
    git ls-files -co --exclude-standard -- '*.h' '*.cpp' ':!vendor'
}

format=$( (command -v xcrun >/dev/null 2>&1 && xcrun --find clang-format) || command -v clang-format || true)
if [ -n "$format" ]; then
    sources | xargs "$format" --dry-run -Werror
    echo "format: clean"
else
    echo "format: skipped, no clang-format"
fi

tidy=$(command -v clang-tidy || true)
[ -n "$tidy" ] || tidy=/opt/homebrew/opt/llvm/bin/clang-tidy
if [ -x "$tidy" ]; then
    sdk=""
    command -v xcrun >/dev/null 2>&1 && sdk="--extra-arg=-isysroot$(xcrun --show-sdk-path)"
    sources | grep '[.]cpp$' | grep -v -e '/canary' -e '/src/web/' -e '/web/pacing' | xargs -P 8 -n 1 "$tidy" --quiet -p build/.cache/dev $sdk
    echo "static analysis: clean"
else
    echo "static analysis: skipped, no clang-tidy"
fi
