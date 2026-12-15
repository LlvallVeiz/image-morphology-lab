#include "image.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Read the next whitespace-separated token, skipping #-comments. */
static int next_token(FILE *f, char *buf, size_t cap) {
    int c;
    do {
        c = fgetc(f);
        if (c == '#') { while (c != '\n' && c != EOF) c = fgetc(f); }
    } while (c != EOF && isspace(c));
    if (c == EOF) return -1;
    size_t n = 0;
    while (c != EOF && !isspace(c)) {
        if (n + 1 < cap) buf[n++] = (char)c;
        c = fgetc(f);
    }
    buf[n] = '\0';
    return 0; /* the single delimiter after the token is consumed */
}

static int read_header(FILE *f, const char *magic2, int *w, int *h) {
    char tok[64];
    if (next_token(f, tok, sizeof tok) != 0) return -1;
    if (tok[0] != 'P' || (tok[1] != magic2[0] && tok[1] != magic2[1]))
        return -1;
    int binary = (tok[1] == magic2[1]);
    if (next_token(f, tok, sizeof tok) != 0) return -1;
    *w = atoi(tok);
    if (next_token(f, tok, sizeof tok) != 0) return -1;
    *h = atoi(tok);
    return binary;
}

Image *image_read_pgm(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    int w = 0, h = 0;
    int binary = read_header(f, "25", &w, &h); /* P2 or P5 */
    char tok[64];
    if (binary < 0 || w <= 0 || h <= 0 ||
        next_token(f, tok, sizeof tok) != 0) { fclose(f); return NULL; }
    int maxval = atoi(tok);
    if (maxval <= 0 || maxval > 65535) { fclose(f); return NULL; }
    Image *img = image_create(w, h);
    if (!img) { fclose(f); return NULL; }
    size_t total = (size_t)w * (size_t)h;
    for (size_t i = 0; i < total; i++) {
        int v;
        if (binary) {
            if (maxval > 255) {
                int hi = fgetc(f), lo = fgetc(f);
                if (hi == EOF || lo == EOF) goto fail;
                v = (hi << 8) | lo;
            } else {
                v = fgetc(f);
                if (v == EOF) goto fail;
            }
        } else {
            if (next_token(f, tok, sizeof tok) != 0) goto fail;
            v = atoi(tok);
        }
        if (v < 0) v = 0;
        if (v > maxval) v = maxval;
        img->data[i] = (uint8_t)((v * 255 + maxval / 2) / maxval);
    }
    fclose(f);
    return img;
fail:
    image_free(img);
    fclose(f);
    return NULL;
}

int image_write_pgm(const Image *img, const char *path, int binary) {
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    fprintf(f, "P%c\n%d %d\n255\n", binary ? '5' : '2',
            img->width, img->height);
    size_t total = (size_t)img->width * (size_t)img->height;
    if (binary) {
        if (fwrite(img->data, 1, total, f) != total) { fclose(f); return -1; }
    } else {
        for (int y = 0; y < img->height; y++) {
            for (int x = 0; x < img->width; x++)
                fprintf(f, "%u%c", image_get(img, x, y),
                        x + 1 == img->width ? '\n' : ' ');
        }
    }
    return fclose(f) == 0 ? 0 : -1;
}

Image *image_read_pbm(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    int w = 0, h = 0;
    int binary = read_header(f, "14", &w, &h); /* P1 or P4 */
    if (binary < 0 || w <= 0 || h <= 0) { fclose(f); return NULL; }
    Image *img = image_create(w, h);
    if (!img) { fclose(f); return NULL; }
    if (binary) {
        int row_bytes = (w + 7) / 8;
        for (int y = 0; y < h; y++)
            for (int b = 0; b < row_bytes; b++) {
                int byte = fgetc(f);
                if (byte == EOF) goto fail;
                for (int bit = 0; bit < 8; bit++) {
                    int x = b * 8 + bit;
                    if (x < w)
                        image_set(img, x, y,
                                  (byte & (0x80 >> bit)) ? 0 : 255);
                }
            }
    } else {
        char tok[64];
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                if (next_token(f, tok, sizeof tok) != 0) goto fail;
                image_set(img, x, y, atoi(tok) ? 0 : 255);
            }
    }
    fclose(f);
    return img;
fail:
    image_free(img);
    fclose(f);
    return NULL;
}

int image_write_pbm(const Image *img, const char *path, int binary) {
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    fprintf(f, "P%c\n%d %d\n", binary ? '4' : '1', img->width, img->height);
    for (int y = 0; y < img->height; y++) {
        if (binary) {
            for (int b = 0; b < (img->width + 7) / 8; b++) {
                int byte = 0;
                for (int bit = 0; bit < 8; bit++) {
                    int x = b * 8 + bit;
                    int black = x < img->width &&
                                image_get(img, x, y) <= 127;
                    if (black) byte |= 0x80 >> bit;
                }
                fputc(byte, f);
            }
        } else {
            for (int x = 0; x < img->width; x++)
                fprintf(f, "%d%c", image_get(img, x, y) <= 127 ? 1 : 0,
                        x + 1 == img->width ? '\n' : ' ');
        }
    }
    return fclose(f) == 0 ? 0 : -1;
}

static int has_pbm_ext(const char *path) {
    size_t n = strlen(path);
    return n >= 4 && strcmp(path + n - 4, ".pbm") == 0;
}

Image *image_read(const char *path) {
    return has_pbm_ext(path) ? image_read_pbm(path) : image_read_pgm(path);
}

int image_write(const Image *img, const char *path) {
    return has_pbm_ext(path) ? image_write_pbm(img, path, 1)
                             : image_write_pgm(img, path, 1);
}
