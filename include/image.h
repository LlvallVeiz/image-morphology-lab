#ifndef IMAGE_H
#define IMAGE_H

#include <stddef.h>
#include <stdint.h>

/* 8-bit grayscale image, row-major. Binary images use values 0 and 255. */
typedef struct {
    int width;
    int height;
    uint8_t *data; /* width * height bytes */
} Image;

Image *image_create(int width, int height);
void image_free(Image *img);
Image *image_clone(const Image *img);
void image_fill(Image *img, uint8_t value);
uint8_t image_get(const Image *img, int x, int y); /* caller ensures bounds */
void image_set(Image *img, int x, int y, uint8_t value);
int image_equal(const Image *a, const Image *b);
long image_count_value(const Image *img, uint8_t value);
Image *image_complement(const Image *img); /* 255 - v */
Image *image_threshold(const Image *img, int threshold); /* > t -> 255 */

/* PGM (P2 ASCII / P5 binary) and PBM (P1 ASCII / P4 binary).
 * PBM convention: 1 = black -> stored as 0, 0 = white -> stored as 255.
 * Return 0 on success, non-zero on failure. */
Image *image_read_pgm(const char *path);
int image_write_pgm(const Image *img, const char *path, int binary);
Image *image_read_pbm(const char *path);
int image_write_pbm(const Image *img, const char *path, int binary);
/* Dispatch on extension: .pbm -> PBM, otherwise PGM. */
Image *image_read(const char *path);
int image_write(const Image *img, const char *path);

#endif
