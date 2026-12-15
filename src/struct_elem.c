#include "morph.h"

#include <stdlib.h>
#include <string.h>

StructElem *se_create(SEShape shape, int size) {
    if (size < 1) size = 1;
    if (size % 2 == 0) size += 1; /* anchor must be the centre */
    StructElem *se = malloc(sizeof *se);
    if (!se) return NULL;
    se->width = se->height = size;
    se->cx = se->cy = size / 2;
    se->mask = calloc((size_t)size * (size_t)size, 1);
    if (!se->mask) { free(se); return NULL; }
    int r = size / 2;
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++) {
            int dx = x - r, dy = y - r, member = 0;
            switch (shape) {
            case SE_SQUARE:  member = 1; break;
            case SE_CROSS:   member = (dx == 0 || dy == 0); break;
            case SE_DISK:    member = (dx * dx + dy * dy <= r * r); break;
            case SE_DIAMOND: member = (abs(dx) + abs(dy) <= r); break;
            }
            se->mask[(size_t)y * (size_t)size + (size_t)x] =
                (uint8_t)member;
        }
    return se;
}

void se_free(StructElem *se) {
    if (!se) return;
    free(se->mask);
    free(se);
}

int se_count(const StructElem *se) {
    int n = 0;
    for (int i = 0; i < se->width * se->height; i++) n += se->mask[i] ? 1 : 0;
    return n;
}

const char *se_shape_name(SEShape shape) {
    switch (shape) {
    case SE_SQUARE: return "square";
    case SE_CROSS: return "cross";
    case SE_DISK: return "disk";
    case SE_DIAMOND: return "diamond";
    }
    return "square";
}

int se_parse_shape(const char *name, SEShape *out) {
    if (strcmp(name, "square") == 0)  { *out = SE_SQUARE;  return 0; }
    if (strcmp(name, "cross") == 0)   { *out = SE_CROSS;   return 0; }
    if (strcmp(name, "disk") == 0)    { *out = SE_DISK;    return 0; }
    if (strcmp(name, "diamond") == 0) { *out = SE_DIAMOND; return 0; }
    return -1;
}
