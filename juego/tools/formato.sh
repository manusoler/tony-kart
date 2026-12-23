#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"
"${CLANG_FORMAT:-$TOOLCHAIN/bin/clang-format}" -i juego/motor/*.{cpp,h} juego/tests/*.{cpp,h}
