# image-morphology-lab

![preview](assets/preview.png)

**Mathematical morphology for computer vision, implemented from scratch in pure C11 — no OpenCV, no image libraries, just gcc and the standard library.** Erosion, dilation, opening, closing, morphological gradient, top-hat, black-hat, hit-or-miss, Zhang–Suen skeletonisation, connected-components labelling with shape statistics, and Otsu thresholding, for both binary and grayscale images, behind a multi-subcommand CLI.

Built by [Muhammad Rivaldy Pratama](https://github.com/LlvallVeiz) (LlvallVeiz).

The preview above is real program output, not a mockup: a deterministic 160×120 synthetic scene (rectangle, disk, ring, bar, plus 60 isolated salt-noise pixels) processed by the C program into PGM panels and rendered by `tools/make_preview.py`. Opening with a 3×3 square structuring element removes all 60 salt pixels — the component count drops from **64 to 4**, exactly the four shapes — and closing with a 9×9 square fills the ring's **45-pixel hole to 0**.

## Why morphology?

Morphological image processing analyses shape by probing an image with a small template, the **structuring element (SE)**. It is the standard toolbox for cleaning segmentation masks, removing noise while preserving object size, filling holes, extracting boundaries and skeletons, and measuring objects — the everyday post-processing layer of computer-vision pipelines. This lab implements the classical algorithms (Serra, Zhang–Suen, Rosenfeld–Pfaltz, Otsu) directly, so every operation can be read, tested, and verified line by line. Theory and sources: [docs/RESEARCH.md](docs/RESEARCH.md).

## Features

- **Binary + grayscale morphology** — erosion (window min), dilation (window max), opening, closing, gradient, top-hat, black-hat; flat structuring elements in `square`, `cross`, `disk`, and `diamond` shapes at any odd size.
- **Hit-or-miss transform** — exact local-pattern detection (the CLI ships an isolated-pixel detector that finds all 60 salt pixels in the demo).
- **Zhang–Suen thinning** — topology-preserving skeletonisation: ring → loop, disk → point, bar → line.
- **Connected components** — two-pass Rosenfeld–Pfaltz labelling with union-find, 4- or 8-connectivity, per-component area, bounding box, and centroid.
- **Otsu thresholding** — parameter-free bimodal threshold from the histogram.
- **PGM (P2/P5) and PBM (P1/P4) I/O** — read/write dispatched by file extension; 16-bit PGM input is scaled to 8-bit.
- **CLI with 13 subcommands** — `erode dilate open close gradient tophat blackhat skeleton hitmiss components otsu batch demo`.
- **47-check test suite** — hand-computed 5×5 cases, erosion/dilation duality, opening/closing idempotence, Otsu on a bimodal histogram, component statistics, format round-trips.

## Quick start

```sh
make            # build build/morph (gcc, C11)
make test       # 47 checks
make demo       # synthetic scene: prints the proof, writes PGM panels
make preview    # re-render assets/preview.png from the demo panels
```

Requires only a C11 compiler and `make`; `make preview` additionally uses Python 3 + Pillow for rendering. No external C dependencies.

## Example output (real run)

```text
$ make test
47 checks, 0 failure(s)
ALL TESTS PASSED

$ ./build/morph demo build/demo_out
image-morphology-lab demo (160x120 synthetic scene)
foreground pixels (noisy):        3681
components before opening (8-conn): 64
components after opening 3x3:       4
foreground pixels after opening:  3613
isolated salt pixels (hit-or-miss): 60
top-hat pixels (removed by opening): 68
ring hole pixels before closing:  45
ring hole pixels after closing 9x9: 0
black-hat pixels (filled by closing): 45
skeleton pixels (Zhang-Suen):     182
Otsu threshold (grayscale twin):  40
components after Otsu threshold:  64
components after opening, by area:
  #1 area=793 bbox=(67,13)-(97,43) centroid=(82.0,28.0)
  #2 area=1008 bbox=(12,14)-(47,41) centroid=(29.5,27.5)
  #3 area=852 bbox=(112,14)-(144,46) centroid=(128.0,30.0)
  #4 area=960 bbox=(20,78)-(139,85) centroid=(79.5,81.5)
panels written to build/demo_out/
```

Reading the numbers: 64 components = 4 shapes + 60 salt pixels; opening leaves exactly the 4 shapes. Top-hat (what opening removed) is 68 px = 60 salt + 8 shape-corner pixels, because a square SE clips the disk/ring curvature slightly. Black-hat (what closing filled) is 45 px, exactly the ring hole. The grayscale twin (background 40, shapes 200, salt 255, pepper 0) gives an Otsu threshold of 40. Full captured output: [examples/demo_output.txt](examples/demo_output.txt); a small hand-verifiable case (7 → 3 components) is in [examples/sample.pgm](examples/sample.pgm) via `sh examples/run_examples.sh`.

## CLI usage

```sh
# clean a mask, then measure the objects in it
./build/morph open mask.pgm cleaned.pgm --se square --size 3
./build/morph components cleaned.pgm

# fill holes with a disk structuring element
./build/morph close mask.pgm filled.pgm --se disk --size 9

# threshold a grayscale image with Otsu, then skeletonise
./build/morph otsu scan.pgm binary.pgm
./build/morph skeleton binary.pgm skeleton.pgm

# every operation at once
./build/morph batch mask.pgm out/ --se diamond --size 5
```

Full command reference: [docs/USAGE.md](docs/USAGE.md).

## Project structure

```text
include/   image.h  morph.h  components.h  demo.h
src/       image.c        image buffer, complement, threshold
           pgm_io.c       PGM P2/P5 + PBM P1/P4 read/write
           struct_elem.c  square/cross/disk/diamond structuring elements
           morph_ops.c    erode/dilate/open/close/gradient/tophat/blackhat/hit-or-miss
           skeleton.c     Zhang-Suen thinning
           components.c   two-pass union-find labelling + statistics
           otsu.c         Otsu threshold
           demo.c         deterministic synthetic scene + proof report
           main.c         CLI subcommands
tests/     test_morph.c   47 checks, hand-computed + property-based
examples/  sample.pgm, run_examples.sh, demo_output.txt
docs/      RESEARCH.md (theory + references), USAGE.md
tools/     make_preview.py (renders assets/preview.png from demo panels)
assets/    preview.png
```

## Design decisions

- **One grayscale core.** Binary morphology is the 0/255 special case of flat grayscale morphology (window min/max), so a single implementation serves both — and duality/idempotence properties hold for both.
- **Border policy:** out-of-bounds samples are ignored (clipped window) for erosion/dilation, so shapes touching the frame are not eroded by the frame itself. Hit-or-miss treats out-of-bounds as background.
- **Deterministic demo.** Salt noise is placed by a fixed-seed LCG with a guaranteed empty 8-neighbourhood, so every headline number is reproducible and explainable (64 = 4 + 60).
- **Naive filtering, honestly.** Erosion/dilation are O(W·H·|SE|). Production code would use separable decomposition or van Herk/Gil–Werman running min/max; the naive version keeps the algorithm readable and is instant at these sizes.
- **No dependencies.** C11 standard library only (plus POSIX `mkdir` for output directories); Pillow is used solely to render the preview image.

## Limitations

- Flat structuring elements only; no non-flat (height-function) SEs, no reconstruction (opening by reconstruction, hole filling by flood fill), no watershed.
- 8-bit grayscale only; colour images must be converted to PGM first.
- Otsu assumes a bimodal histogram; uneven illumination needs adaptive thresholding, which is out of scope.
- Skeletonisation is Zhang–Suen only (no medial-axis distance transform, no pruning of spurious branches).

## Skills

C11 · computer vision · morphological image processing · binary/grayscale image analysis · connected-components labelling · union-find · Zhang–Suen thinning · Otsu thresholding · PGM/PBM formats · CLI design · property-based testing (duality, idempotence) · Make

## License

MIT — see [LICENSE](LICENSE).
