#ifndef MORPH_H
#define MORPH_H

#include "image.h"

/* Structuring element: odd-sized binary mask with a centre anchor. */
typedef enum { SE_SQUARE, SE_CROSS, SE_DISK, SE_DIAMOND } SEShape;

typedef struct {
    int width;
    int height;
    int cx;      /* anchor column */
    int cy;      /* anchor row */
    uint8_t *mask; /* width * height, 1 = member */
} StructElem;

/* size is the full width/height; forced odd and >= 1. */
StructElem *se_create(SEShape shape, int size);
void se_free(StructElem *se);
int se_count(const StructElem *se);
const char *se_shape_name(SEShape shape);
int se_parse_shape(const char *name, SEShape *out); /* 0 on success */

/* Grayscale morphology (binary images are the 0/255 special case).
 * Border policy: out-of-bounds samples are ignored (clipped window),
 * so erosion does not shrink shapes merely for touching the border. */
Image *morph_erode(const Image *img, const StructElem *se);
Image *morph_dilate(const Image *img, const StructElem *se);
Image *morph_open(const Image *img, const StructElem *se);   /* erode, dilate */
Image *morph_close(const Image *img, const StructElem *se);  /* dilate, erode */
Image *morph_gradient(const Image *img, const StructElem *se); /* dilate - erode */
Image *morph_tophat(const Image *img, const StructElem *se);   /* img - open */
Image *morph_blackhat(const Image *img, const StructElem *se); /* close - img */

/* Binary hit-or-miss: pixels where fg_se fits the foreground AND
 * bg_se fits the background. Both SEs share the same anchor position. */
Image *morph_hit_or_miss(const Image *binary, const StructElem *fg_se,
                         const StructElem *bg_se);

/* Zhang-Suen thinning of a binary image to a 1-pixel-wide skeleton. */
Image *morph_skeleton(const Image *binary);

/* Otsu threshold (0..255) maximising between-class variance. */
int otsu_threshold(const Image *img);

#endif
