#!/bin/sh
# Run the CLI end-to-end on examples/sample.pgm.
# Outputs land in build/examples_out/ (gitignored).
set -e
cd "$(dirname "$0")/.."
make -s all
mkdir -p build/examples_out

echo "== components before opening =="
./build/morph components examples/sample.pgm
echo
echo "== opening 3x3 (removes salt) =="
./build/morph open examples/sample.pgm build/examples_out/opened.pgm --se square --size 3
./build/morph components build/examples_out/opened.pgm
echo
echo "== closing 5x5 (fills the ring hole) =="
./build/morph close build/examples_out/opened.pgm build/examples_out/closed.pgm --se square --size 5
echo
echo "== skeleton + hit-or-miss =="
./build/morph skeleton build/examples_out/opened.pgm build/examples_out/skeleton.pgm
./build/morph hitmiss examples/sample.pgm build/examples_out/isolated.pgm
echo
echo "== Otsu on the demo grayscale panel =="
./build/morph demo build/demo_out >/dev/null
./build/morph otsu build/demo_out/gray.pgm build/examples_out/otsu.pgm
echo
echo "== batch: every operation into build/examples_out/batch =="
./build/morph batch examples/sample.pgm build/examples_out/batch --se disk --size 5
