#ifndef COMPONENTS_H
#define COMPONENTS_H

#include "image.h"

typedef struct {
    int label;          /* 1-based */
    long area;          /* pixel count */
    int min_x, min_y, max_x, max_y; /* inclusive bounding box */
    double centroid_x, centroid_y;
} ComponentStats;

typedef struct {
    int width;
    int height;
    int count;          /* number of foreground components */
    int *labels;        /* width*height, 0 = background, else 1..count */
    ComponentStats *stats; /* count entries, stats[i].label == i+1 */
} Components;

/* Two-pass connected-components labelling with union-find.
 * Foreground = pixels > 127. connectivity is 4 or 8. */
Components *components_label(const Image *binary, int connectivity);
void components_free(Components *c);
/* Render labels as a grayscale image scaled for viewing (0 stays 0). */
Image *components_render_gray(const Components *c);

#endif
