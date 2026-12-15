#include "morph.h"

#include <stdlib.h>
#include <string.h>

/* Zhang-Suen thinning (1984). Neighbours of P1, clockwise from north:
 *   P9 P2 P3
 *   P8 P1 P4
 *   P7 P6 P5
 * A pixel is deleted in sub-iteration 1 when 2<=B<=6, A==1,
 * P2*P4*P6==0 and P4*P6*P8==0; sub-iteration 2 replaces the last
 * two products with P2*P4*P8==0 and P2*P6*P8==0. B = foreground
 * neighbour count, A = 0->1 transitions in the ordered sequence. */
Image *morph_skeleton(const Image *binary) {
    int w = binary->width, h = binary->height;
    Image *img = image_create(w, h);
    if (!img) return NULL;
    for (int i = 0; i < w * h; i++)
        img->data[i] = binary->data[i] > 127 ? 1 : 0;
    uint8_t *to_delete = malloc((size_t)w * (size_t)h);
    if (!to_delete) { image_free(img); return NULL; }

    static const int dx[8] = {0, 1, 1, 1, 0, -1, -1, -1};  /* P2..P9 */
    static const int dy[8] = {-1, -1, 0, 1, 1, 1, 0, -1};

    int changed = 1;
    while (changed) {
        changed = 0;
        for (int step = 0; step < 2; step++) {
            memset(to_delete, 0, (size_t)w * (size_t)h);
            for (int y = 1; y < h - 1; y++)
                for (int x = 1; x < w - 1; x++) {
                    if (!image_get(img, x, y)) continue;
                    int p[8];
                    for (int k = 0; k < 8; k++)
                        p[k] = image_get(img, x + dx[k], y + dy[k]) ? 1 : 0;
                    int b = 0, a = 0;
                    for (int k = 0; k < 8; k++) {
                        b += p[k];
                        if (p[k] == 0 && p[(k + 1) % 8] == 1) a++;
                    }
                    if (b < 2 || b > 6 || a != 1) continue;
                    /* p[0]=P2 p[2]=P4 p[4]=P6 p[6]=P8 */
                    int cond = (step == 0)
                        ? (p[0] * p[2] * p[4] == 0 && p[2] * p[4] * p[6] == 0)
                        : (p[0] * p[2] * p[6] == 0 && p[0] * p[4] * p[6] == 0);
                    if (cond) to_delete[(size_t)y * (size_t)w + (size_t)x] = 1;
                }
            for (int i = 0; i < w * h; i++)
                if (to_delete[i]) { img->data[i] = 0; changed = 1; }
        }
    }
    free(to_delete);
    for (int i = 0; i < w * h; i++) img->data[i] = img->data[i] ? 255 : 0;
    return img;
}
