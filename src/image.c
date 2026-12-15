#include "image.h"

#include <stdlib.h>
#include <string.h>

Image *image_create(int width, int height) {
    if (width <= 0 || height <= 0) return NULL;
    Image *img = malloc(sizeof *img);
    if (!img) return NULL;
    img->width = width;
    img->height = height;
    img->data = calloc((size_t)width * (size_t)height, 1);
    if (!img->data) { free(img); return NULL; }
    return img;
}

void image_free(Image *img) {
    if (!img) return;
    free(img->data);
    free(img);
}

Image *image_clone(const Image *img) {
    if (!img) return NULL;
    Image *copy = image_create(img->width, img->height);
    if (copy) memcpy(copy->data, img->data,
                     (size_t)img->width * (size_t)img->height);
    return copy;
}

void image_fill(Image *img, uint8_t value) {
    memset(img->data, value, (size_t)img->width * (size_t)img->height);
}

uint8_t image_get(const Image *img, int x, int y) {
    return img->data[(size_t)y * (size_t)img->width + (size_t)x];
}

void image_set(Image *img, int x, int y, uint8_t value) {
    img->data[(size_t)y * (size_t)img->width + (size_t)x] = value;
}

int image_equal(const Image *a, const Image *b) {
    if (!a || !b || a->width != b->width || a->height != b->height) return 0;
    return memcmp(a->data, b->data,
                  (size_t)a->width * (size_t)a->height) == 0;
}

long image_count_value(const Image *img, uint8_t value) {
    long n = 0;
    size_t total = (size_t)img->width * (size_t)img->height;
    for (size_t i = 0; i < total; i++) if (img->data[i] == value) n++;
    return n;
}

Image *image_complement(const Image *img) {
    Image *out = image_create(img->width, img->height);
    if (!out) return NULL;
    size_t total = (size_t)img->width * (size_t)img->height;
    for (size_t i = 0; i < total; i++) out->data[i] = (uint8_t)(255 - img->data[i]);
    return out;
}

Image *image_threshold(const Image *img, int threshold) {
    Image *out = image_create(img->width, img->height);
    if (!out) return NULL;
    size_t total = (size_t)img->width * (size_t)img->height;
    for (size_t i = 0; i < total; i++)
        out->data[i] = img->data[i] > threshold ? 255 : 0;
    return out;
}
