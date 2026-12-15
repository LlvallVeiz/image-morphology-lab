# Research notes — mathematical morphology

These notes summarise the theory this project implements and where each
algorithm comes from. Everything here is implemented from scratch in
`src/`; no image-processing library is used.

## Background

Mathematical morphology, founded by Georges Matheron and Jean Serra at
the École des Mines de Paris in the 1960s, analyses image structure by
probing it with a small template called a **structuring element (SE)**.
Where linear filtering asks "what is the weighted average here?",
morphology asks "does this shape fit here?" — which makes it the right
tool for cleaning binary masks, separating touching objects, extracting
boundaries and skeletons, and measuring shapes in computer-vision
pipelines (document analysis, microscopy, industrial inspection,
medical-image segmentation post-processing).

## Core operations

For a grayscale image `f` and a flat structuring element `B`:

- **Erosion** `(f ⊖ B)(x) = min { f(x+b) : b ∈ B }` — shrinks bright
  regions, deletes features smaller than `B`.
- **Dilation** `(f ⊕ B)(x) = max { f(x+b) : b ∈ B }` — grows bright
  regions, fills narrow gaps.
- Erosion and dilation are **dual**: eroding an image equals
  complementing, dilating, and complementing again. The test suite
  checks this identity pixel-for-pixel.
- **Opening** `f ∘ B = (f ⊖ B) ⊕ B` removes bright features that
  cannot contain `B` (salt noise, thin protrusions) while restoring
  surviving shapes to (approximately) their original size.
- **Closing** `f • B = (f ⊕ B) ⊖ B` fills dark holes and gaps smaller
  than `B`. Opening and closing are both **idempotent** — applying
  them twice changes nothing the second time — and opening is
  anti-extensive (`f ∘ B ≤ f`) while closing is extensive
  (`f • B ≥ f`). All three properties are unit-tested here.
- **Morphological gradient** `(f ⊕ B) − (f ⊖ B)` highlights edges as
  the band where dilation and erosion disagree.
- **Top-hat** `f − (f ∘ B)` extracts bright details smaller than `B`
  (exactly what opening removed); **black-hat** `(f • B) − f` extracts
  dark details smaller than `B` (exactly what closing filled). In the
  demo, top-hat = 68 px (60 salt pixels + 8 shape-corner pixels) and
  black-hat = 45 px (the ring hole), matching the opening/closing
  bookkeeping.
- **Hit-or-miss** detects exact local patterns: a pixel matches when
  the foreground SE fits the foreground *and* the background SE fits
  the background. With fg = {centre} and bg = {4-neighbours} it finds
  isolated pixels — the demo counts all 60 salt pixels this way.

## Structuring elements

Shape matters as much as size. This project provides `square`, `cross`,
`disk`, and `diamond` SEs of any odd size. A square SE preserves
axis-aligned rectangles exactly but rounds disks (the demo disk loses a
few boundary pixels under a 3×3 square opening); a disk SE is the
isotropic choice for round objects; cross/diamond SEs respect
4-connectivity and are cheaper for the same radius.

## Skeletonisation (Zhang–Suen)

Zhang & Suen (1984) thin a binary shape to a 1-pixel-wide skeleton by
repeatedly deleting border pixels that are not endpoints and whose
removal does not disconnect the shape (the `A(P1) = 1` transition
condition), in two alternating sub-iterations so deletions do not
interfere. Topology is preserved: the demo ring thins to a closed
loop, the disk to a point, the bar to a line segment, and the rectangle
to a short segment — exactly the medial-axis intuition.

## Connected components (Rosenfeld–Pfaltz)

The two-pass labelling of Rosenfeld & Pfaltz (1966) scans the image
once, assigning provisional labels from already-scanned neighbours and
recording label equivalences in a union-find (disjoint-set) structure;
a second pass resolves each label to its root and compacts roots to
`1..count`. Statistics (area, bounding box, centroid) accumulate in
the same second pass. Connectivity choice matters: diagonal neighbours
merge under 8-connectivity but not 4-connectivity — both are supported
and tested. Component counting is how the demo *proves* opening worked:
64 components (4 shapes + 60 salt pixels) become 4.

## Otsu thresholding

Otsu (1979) picks the threshold maximising between-class variance of
the intensity histogram — equivalently minimising within-class
variance. It needs no parameters and works when the histogram is
bimodal. The demo's grayscale twin (background 40, shapes 200, salt
255, pepper 0) yields threshold 40, separating background+pepper from
shapes+salt. On unimodal or unevenly lit images Otsu can fail; that is
a documented limitation, not a bug.

## Design choices in this implementation

- **Flat SEs only.** Grayscale morphology with flat SEs is min/max
  filtering; non-flat (height-function) SEs are out of scope.
- **Border policy:** out-of-bounds samples are ignored (clipped
  window) for erosion/dilation, so shapes touching the border are not
  eroded by the frame itself. Hit-or-miss treats out-of-bounds as
  background, so patterns cannot match partially outside the image.
- **Naive O(W·H·|B|) filtering.** For the image sizes here this is
  instant; production code would use separable decomposition (square =
  row then column pass) or van Herk/Gil–Werman running min/max for
  O(1) per pixel regardless of SE size.
- **Deterministic demo.** A fixed-seed LCG places salt noise with a
  guaranteed empty 8-neighbourhood, so every headline number is
  reproducible and analytically explainable (64 = 4 + 60).

## References

1. J. Serra, *Image Analysis and Mathematical Morphology*, Academic
   Press, 1982.
2. R. C. Gonzalez and R. E. Woods, *Digital Image Processing*, 4th
   edition, Pearson, 2018. (Chapter 9, Morphological Image
   Processing.)
3. P. Soille, *Morphological Image Analysis: Principles and
   Applications*, 2nd edition, Springer, 2003.
   https://doi.org/10.1007/978-3-662-05088-0
4. R. M. Haralick, S. R. Sternberg, and X. Zhuang, "Image Analysis
   Using Mathematical Morphology," *IEEE Transactions on Pattern
   Analysis and Machine Intelligence*, 1987.
   https://doi.org/10.1109/TPAMI.1987.4767889
5. T. Y. Zhang and C. Y. Suen, "A Fast Parallel Algorithm for Thinning
   Digital Patterns," *Communications of the ACM*, 1984.
   https://doi.org/10.1145/357994.358023
6. A. Rosenfeld and J. L. Pfaltz, "Sequential Operations in Digital
   Picture Processing," *Journal of the ACM*, 1966.
   https://doi.org/10.1145/321356.321357
7. N. Otsu, "A Threshold Selection Method from Gray-Level Histograms,"
   *IEEE Transactions on Systems, Man, and Cybernetics*, 1979.
   https://doi.org/10.1109/TSMC.1979.4310076
