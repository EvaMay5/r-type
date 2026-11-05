#!/usr/bin/env bash
# Formats every tracked .cpp/.hpp file with the exact clang-format version used by the CI.
#
#   ./scripts/format.sh           format the files in place
#   ./scripts/format.sh --check   only check (what the CI runs), prints nothing when all is fine
#
# The first run installs clang-format in .tools/ (ignored by git). It needs python3 with venv
# (on Ubuntu/Debian: sudo apt install python3-venv).
set -euo pipefail

# Keep this version in sync with scripts/format.ps1.
VERSION=18.1.3

ROOT=$(git rev-parse --show-toplevel)
TOOLS="$ROOT/.tools/clang-format-$VERSION"
CLANG_FORMAT="$TOOLS/bin/clang-format"

if [ ! -x "$CLANG_FORMAT" ]; then
    echo "Installing clang-format $VERSION in .tools/ (only the first time)..."
    if ! python3 -m venv "$TOOLS" || ! "$TOOLS/bin/pip" install --quiet "clang-format==$VERSION"; then
        rm -rf "$TOOLS"
        echo "error: could not install clang-format $VERSION." >&2
        echo "       On Ubuntu/Debian, install venv first: sudo apt install python3-venv" >&2
        exit 1
    fi
fi

cd "$ROOT"
case "${1:-}" in
    --check)
        "$CLANG_FORMAT" --version
        git ls-files -z '*.cpp' '*.hpp' | xargs -0 "$CLANG_FORMAT" --dry-run --Werror
        ;;
    "")
        git ls-files -z '*.cpp' '*.hpp' | xargs -0 "$CLANG_FORMAT" -i
        echo "Formatted with clang-format $VERSION. Review with 'git diff', then commit."
        ;;
    *)
        echo "usage: $0 [--check]" >&2
        exit 2
        ;;
esac
