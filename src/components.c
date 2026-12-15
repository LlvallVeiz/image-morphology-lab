#include "components.h"

#include <stdlib.h>
#include <string.h>

/* Union-find with path compression (Rosenfeld & Pfaltz two-pass
 * labelling, 1966): pass 1 assigns provisional labels from already
 * scanned neighbours and records equivalences; pass 2 resolves roots
 * and compacts them to 1..count while accumulating statistics. */
static int uf_find(int *parent, int x) {
    int root = x;
    while (parent[root] != root) root = parent[root];
    while (parent[x] != root) { int next = parent[x]; parent[x] = root; x = next; }
    return root;
}

static void uf_union(int *parent, int a, int b) {
    a = uf_find(parent, a);
    b = uf_find(parent, b);
    if (a != b) parent[b < a ? a : b] = b < a ? b : a;
}

Components *components_label(const Image *binary, int connectivity) {
    int w = binary->width, h = binary->height;
    Components *c = calloc(1, sizeof *c);
    if (!c) return NULL;
    c->width = w;
    c->height = h;
    c->labels = calloc((size_t)w * (size_t)h, sizeof(int));
    int *parent = malloc(sizeof(int) * ((size_t)w * (size_t)h + 1));
    if (!c->labels || !parent) { components_free(c); free(parent); return NULL; }

    int next_label = 0;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            if (image_get(binary, x, y) <= 127) continue;
            /* already-scanned neighbours */
            int neigh[4], n = 0;
            if (x > 0) neigh[n++] = c->labels[(size_t)y * w + (x - 1)];
            if (y > 0) neigh[n++] = c->labels[(size_t)(y - 1) * w + x];
            if (connectivity == 8 && y > 0 && x > 0)
                neigh[n++] = c->labels[(size_t)(y - 1) * w + (x - 1)];
            if (connectivity == 8 && y > 0 && x + 1 < w)
                neigh[n++] = c->labels[(size_t)(y - 1) * w + (x + 1)];
            int label = 0;
            for (int i = 0; i < n; i++)
                if (neigh[i] && (!label || neigh[i] < label)) label = neigh[i];
            if (!label) {
                label = ++next_label;
                parent[label] = label;
            }
            c->labels[(size_t)y * w + x] = label;
            for (int i = 0; i < n; i++)
                if (neigh[i]) uf_union(parent, label, neigh[i]);
        }

    /* compact roots to 1..count */
    int *remap = calloc((size_t)next_label + 1, sizeof(int));
    if (!remap) { components_free(c); free(parent); return NULL; }
    int count = 0;
    for (int i = 1; i <= next_label; i++)
        if (uf_find(parent, i) == i) remap[i] = ++count;
    c->count = count;
    c->stats = calloc((size_t)(count ? count : 1), sizeof(ComponentStats));
    if (!c->stats) { free(remap); components_free(c); free(parent); return NULL; }
    for (int i = 0; i < count; i++) {
        c->stats[i].label = i + 1;
        c->stats[i].min_x = w; c->stats[i].min_y = h;
        c->stats[i].max_x = -1; c->stats[i].max_y = -1;
    }
    double *sum_x = calloc((size_t)(count ? count : 1), sizeof(double));
    double *sum_y = calloc((size_t)(count ? count : 1), sizeof(double));
    if (!sum_x || !sum_y) {
        free(sum_x); free(sum_y); free(remap);
        components_free(c); free(parent);
        return NULL;
    }
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int lab = c->labels[(size_t)y * w + x];
            if (!lab) continue;
            lab = remap[uf_find(parent, lab)];
            c->labels[(size_t)y * w + x] = lab;
            ComponentStats *s = &c->stats[lab - 1];
            s->area++;
            if (x < s->min_x) s->min_x = x;
            if (y < s->min_y) s->min_y = y;
            if (x > s->max_x) s->max_x = x;
            if (y > s->max_y) s->max_y = y;
            sum_x[lab - 1] += x;
            sum_y[lab - 1] += y;
        }
    for (int i = 0; i < count; i++) {
        c->stats[i].centroid_x = sum_x[i] / (double)c->stats[i].area;
        c->stats[i].centroid_y = sum_y[i] / (double)c->stats[i].area;
    }
    free(sum_x);
    free(sum_y);
    free(remap);
    free(parent);
    return c;
}

void components_free(Components *c) {
    if (!c) return;
    free(c->labels);
    free(c->stats);
    free(c);
}

Image *components_render_gray(const Components *c) {
    Image *out = image_create(c->width, c->height);
    if (!out) return NULL;
    for (int i = 0; i < c->width * c->height; i++) {
        int lab = c->labels[i];
        out->data[i] = lab ? (uint8_t)(40 + (lab * 53) % 216) : 0;
    }
    return out;
}
