#!/bin/sh
set -eu
here=$(cd "$(dirname "$0")" && pwd)
target=${1:-$HOME/.local/share/blackfrost/$(head -n 1 "$here/VERSION")}
if [ -e "$target" ]; then
    echo "$target is already there; nothing was changed" >&2
    exit 1
fi
missing=""
for tool in cmake ninja glslang spirv-cross python3 "${CXX:-clang++}"; do
    command -v "$tool" >/dev/null 2>&1 || missing="$missing $tool"
done
if [ -n "$missing" ]; then
    echo "install these first:$missing" >&2
    exit 1
fi
mkdir -p "$(dirname "$target")"
cp -R "$here" "$target"
echo "installed to $target"
echo "add it to your PATH: export PATH=\"$target/bin:\$PATH\""
