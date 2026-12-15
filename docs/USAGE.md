# Usage

Build with `make` (gcc, C11, no external dependencies). The binary is
`build/morph`.

## Commands

```text
morph <op> <in> <out> [--se SHAPE] [--size N]
    op:    erode | dilate | open | close | gradient | tophat | blackhat
    SHAPE: square | cross | disk | diamond   (default: square)
    N:     structuring-element size, forced odd (default: 3)
morph skeleton <in> <out>            Zhang-Suen thinning (input thresholded at 127)
morph hitmiss <in> <out>             isolated foreground pixels
morph components <in> [--connectivity 4|8] [--threshold N]
morph otsu <in> [out]                print Otsu threshold; optional binary output
morph batch <in> <outdir> [--se SHAPE] [--size N]
morph demo [outdir]                  synthetic-scene proof + PGM panels
morph help
```

Input/output formats are chosen by extension: `.pbm` reads/writes PBM
(P1/P4), anything else PGM (P2/P5, maxval up to 65535 on read, scaled
to 8-bit). Binary images use 0 = background, 255 = foreground; in PBM
files the usual convention applies (1 = black), so a white-on-black
mask round-trips unchanged.

## Examples

```sh
# remove salt noise, then count what is left
./build/morph open examples/sample.pgm /tmp/opened.pgm --se square --size 3
./build/morph components /tmp/opened.pgm

# fill holes with a disk structuring element
./build/morph close mask.pgm filled.pgm --se disk --size 9

# threshold a grayscale scan with Otsu, then label the result
./build/morph otsu scan.pgm binary.pgm
./build/morph components binary.pgm --connectivity 4

# every operation at once
./build/morph batch mask.pgm out/ --se diamond --size 5
```

## Notes

- Grayscale erosion/dilation are window min/max filters, so the same
  commands work on grayscale and binary images.
- `--size` is the full width of the structuring element: `--size 9`
  means a 9×9 element with radius 4.
- `components --threshold N` binarises first (`pixel > N` is
  foreground); without it, foreground is `pixel > 127`.
- Exit code is non-zero on unreadable input, unknown commands, or
  unwritable output; errors go to stderr.
