#ifndef DEMO_H
#define DEMO_H

#include "image.h"

/* Deterministic synthetic scene: rectangle, disk, ring (with a hole),
 * and a thick bar on a 160x120 canvas, plus isolated salt-noise pixels.
 * If gray_out is non-NULL it receives a grayscale twin (bg 40, fg 200,
 * salt 255, pepper 0) used for the Otsu demonstration. */
Image *demo_make_synthetic(Image **gray_out);

/* Run the full demonstration, writing PGM panels + stats.txt into
 * out_dir (created by the caller / Makefile) and printing a report
 * to stdout. Returns 0 on success. */
int demo_run(const char *out_dir);

#endif
