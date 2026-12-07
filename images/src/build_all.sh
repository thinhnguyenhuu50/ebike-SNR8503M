#!/usr/bin/env bash
# Rebuild every report figure into the parent folder (images/*.png at 300 dpi or 150 dpi for Graphviz,
# plus images/*.pdf as vector files for LaTeX).
# Needs: Graphviz (dot) and Python 3 with matplotlib, numpy, schemdraw and Pillow.
# Usage: ./build_all.sh            (or PY=/path/to/python ./build_all.sh)
set -euo pipefail
cd "$(dirname "$0")"
PY=${PY:-python3}
for f in *.dot; do
    n=${f%.dot}
    dot -Tpng -Gdpi=150 "$f" -o "../$n.png"
    dot -Tpdf "$f" -o "../$n.pdf"
    echo "dot  $n"
done
for f in ch*.py; do
    "$PY" "$f" > /dev/null
    echo "py   ${f%.py}"
done
