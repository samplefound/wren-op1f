#!/bin/bash
# Builds build/wren.pack. Give it a clone of open-field that has open-xy/ and its compiler set up inside it.
# It writes a file here and nothing else: no unit is looked for or touched.
set -eo pipefail
cd "$(dirname "$0")/.."; HERE="$PWD"; OF="${1:?give the folder of an open-field clone}"
mkdir -p build; rm -f build/wren.pack
# The clone builds whatever this link names, so it is pointed here every time: another copy of this repo may have used it.
[ -L "$OF/wren_op1f" ] || [ ! -e "$OF/wren_op1f" ] || { echo "$OF/wren_op1f is not a link: move it away first" >&2; exit 1; }
ln -sfn "$HERE" "$OF/wren_op1f"
cd "$OF"; mkdir -p out
python3 -I tools/pack_build.py card --recipe wren_op1f/wren/recipe.json --out wren_op1f/wren/wren_card.s
python3 -I tools/pack_build.py build3 --recipe wren_op1f/wren/recipe.json --profile profiles/op1f-1.7.3.json --out "$HERE/build/wren.pack" | tail -1
python3 -I tools/pack_build.py check --pack "$HERE/build/wren.pack" | tail -8
