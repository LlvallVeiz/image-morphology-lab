#include "morph.h"

#include <stdlib.h>

/* Flat grayscale erosion (window minimum) / dilation (window maximum).
 * Out-of-bounds samples are skipped (clipped window at the border). */
static Image *minmax_filter(const Image *img, const StructElem *se, int is_max) {
    Image *out = image_create(img->width, img->height);
    if (!out) return NULL;
    for (int y = 0; y < img->height; y++)
        for (int x = 0; x < img->width; x++) {
            int best = is_max ? 0 : 255, seen = 0;
            for (int sy = 0; sy < se->height; sy++)
                for (int sx = 0; sx < se->width; sx++) {
                    if (!se->mask[(size_t)sy * (size_t)se->width + (size_t)sx])
                        continue;
                    int ix = x + sx - se->cx, iy = y + sy - se->cy;
                    if (ix < 0 || iy < 0 || ix >= img->width ||
                        iy >= img->height)
                        continue;
                    int v = image_get(img, ix, iy);
                    if (!seen || (is_max ? v > best : v < best)) best = v;
                    seen = 1;
                }
            image_set(out, x, y, (uint8_t)(seen ? best : 0));
        }
    return out;
}

Image *morph_erode(const Image *img, const StructElem *se) {
    return minmax_filter(img, se, 0);
}

Image *morph_dilate(const Image *img, const StructElem *se) {
    return minmax_filter(img, se, 1);
}

Image *morph_open(const Image *img, const StructElem *se) {
    Image *eroded = morph_erode(img, se);
    if (!eroded) return NULL;
    Image *out = morph_dilate(eroded, se);
    image_free(eroded);
    return out;
}

Image *morph_close(const Image *img, const StructElem *se) {
    Image *dilated = morph_dilate(img, se);
    if (!dilated) return NULL;
    Image *out = morph_erode(dilated, se);
    image_free(dilated);
    return out;
}

static Image *subtract_clamped(const Image *a, const Image *b) {
    Image *out = image_create(a->width, a->height);
    if (!out) return NULL;
    size_t total = (size_t)a->width * (size_t)a->height;
    for (size_t i = 0; i < total; i++) {
        int d = (int)a->data[i] - (int)b->data[i];
        out->data[i] = (uint8_t)(d < 0 ? 0 : d);
    }
    return out;
}

Image *morph_gradient(const Image *img, const StructElem *se) {
    Image *dilated = morph_dilate(img, se);
    Image *eroded = morph_erode(img, se);
    if (!dilated || !eroded) {
        image_free(dilated); image_free(eroded);
        return NULL;
    }
    Image *out = subtract_clamped(dilated, eroded);
    image_free(dilated);
    image_free(eroded);
    return out;
}

Image *morph_tophat(const Image *img, const StructElem *se) {
    Image *opened = morph_open(img, se);
    if (!opened) return NULL;
    Image *out = subtract_clamped(img, opened);
    image_free(opened);
    return out;
}

Image *morph_blackhat(const Image *img, const StructElem *se) {
    Image *closed = morph_close(img, se);
    if (!closed) return NULL;
    Image *out = subtract_clamped(closed, img);
    image_free(closed);
    return out;
}

/* Binary erosion test: every SE member must land on foreground.
 * Out-of-bounds counts as background, so patterns cannot match
 * partially outside the image. */
static int fits(const Image *binary, const StructElem *se, int x, int y,
                int want_foreground) {
    for (int sy = 0; sy < se->height; sy++)
        for (int sx = 0; sx < se->width; sx++) {
            if (!se->mask[(size_t)sy * (size_t)se->width + (size_t)sx])
                continue;
            int ix = x + sx - se->cx, iy = y + sy - se->cy;
            int fg = ix >= 0 && iy >= 0 && ix < binary->width &&
                     iy < binary->height && image_get(binary, ix, iy) > 127;
            if (fg != want_foreground) return 0;
        }
    return 1;
}

Image *morph_hit_or_miss(const Image *binary, const StructElem *fg_se,
                         const StructElem *bg_se) {
    Image *out = image_create(binary->width, binary->height);
    if (!out) return NULL;
    for (int y = 0; y < binary->height; y++)
        for (int x = 0; x < binary->width; x++)
            image_set(out, x, y,
                      (fits(binary, fg_se, x, y, 1) &&
                       fits(binary, bg_se, x, y, 0)) ? 255 : 0);
    return out;
}
