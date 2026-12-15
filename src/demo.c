#include "demo.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "components.h"
#include "morph.h"

#define SCENE_W 160
#define SCENE_H 120
#define RING_CX 128
#define RING_CY 30
#define RING_HOLE_R 4

static unsigned rng_state;
static unsigned rng_next(void) { /* deterministic LCG, no rand() */
    rng_state = rng_state * 1664525u + 1013904223u;
    return rng_state >> 8;
}

static int isolated_empty(const Image *img, int x, int y) {
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
            int ix = x + dx, iy = y + dy;
            if (ix < 0 || iy < 0 || ix >= img->width || iy >= img->height)
                return 0;
            if (image_get(img, ix, iy) > 127) return 0;
        }
    return 1;
}

Image *demo_make_synthetic(Image **gray_out) {
    Image *img = image_create(SCENE_W, SCENE_H);
    if (!img) return NULL;
    /* rectangle */
    for (int y = 14; y <= 41; y++)
        for (int x = 12; x <= 47; x++) image_set(img, x, y, 255);
    /* disk */
    for (int y = 0; y < SCENE_H; y++)
        for (int x = 0; x < SCENE_W; x++) {
            int dx = x - 82, dy = y - 28;
            if (dx * dx + dy * dy <= 16 * 16) image_set(img, x, y, 255);
            /* ring with a hole of radius RING_HOLE_R */
            dx = x - RING_CX; dy = y - RING_CY;
            int d2 = dx * dx + dy * dy;
            if (d2 >= RING_HOLE_R * RING_HOLE_R && d2 <= 17 * 17)
                image_set(img, x, y, 255);
        }
    /* thick horizontal bar */
    for (int y = 78; y <= 85; y++)
        for (int x = 20; x <= 139; x++) image_set(img, x, y, 255);

    Image *gray = NULL;
    if (gray_out) {
        gray = image_create(SCENE_W, SCENE_H);
        if (!gray) { image_free(img); return NULL; }
        for (int i = 0; i < SCENE_W * SCENE_H; i++)
            gray->data[i] = img->data[i] ? 200 : 40;
    }

    /* isolated salt noise: guaranteed 8-neighbourhood empty, so each
     * salt pixel is its own component and opening must remove it */
    rng_state = 12345u;
    int placed = 0;
    for (int attempt = 0; attempt < 400 && placed < 60; attempt++) {
        int x = 2 + (int)(rng_next() % (SCENE_W - 4));
        int y = 2 + (int)(rng_next() % (SCENE_H - 4));
        if (!isolated_empty(img, x, y)) continue;
        image_set(img, x, y, 255);
        if (gray) image_set(gray, x, y, 255);
        placed++;
    }
    /* pepper noise in the grayscale twin only */
    if (gray) {
        int pepper = 0;
        for (int attempt = 0; attempt < 400 && pepper < 40; attempt++) {
            int x = 2 + (int)(rng_next() % (SCENE_W - 4));
            int y = 2 + (int)(rng_next() % (SCENE_H - 4));
            if (image_get(gray, x, y) != 40) continue;
            image_set(gray, x, y, 0);
            pepper++;
        }
        *gray_out = gray;
    }
    return img;
}

static int write_panel(const Image *img, const char *dir, const char *name) {
    char path[512];
    snprintf(path, sizeof path, "%s/%s", dir, name);
    return image_write_pgm(img, path, 1);
}

static long hole_pixels(const Image *img) {
    long n = 0;
    for (int y = 0; y < img->height; y++)
        for (int x = 0; x < img->width; x++) {
            int dx = x - RING_CX, dy = y - RING_CY;
            if (dx * dx + dy * dy < RING_HOLE_R * RING_HOLE_R &&
                image_get(img, x, y) <= 127)
                n++;
        }
    return n;
}

int demo_run(const char *out_dir) {
    mkdir(out_dir, 0777); /* ignore EEXIST; parent must exist */
    Image *gray = NULL;
    Image *noisy = demo_make_synthetic(&gray);
    if (!noisy || !gray) { image_free(noisy); image_free(gray); return 1; }

    StructElem *sq3 = se_create(SE_SQUARE, 3);
    StructElem *sq9 = se_create(SE_SQUARE, 9);
    Image *opened = morph_open(noisy, sq3);
    Image *closed = morph_close(opened, sq9);
    Image *gradient = morph_gradient(opened, sq3);
    Image *tophat = morph_tophat(noisy, sq3);
    Image *blackhat = morph_blackhat(opened, sq9);
    Image *skeleton = morph_skeleton(opened);
    Components *before = components_label(noisy, 8);
    Components *after = components_label(opened, 8);
    Image *comp_gray = components_render_gray(after);

    /* hit-or-miss for isolated pixels: fg = centre only,
     * bg = 4-neighbours must be background */
    StructElem *fg = se_create(SE_SQUARE, 3);
    StructElem *bg = se_create(SE_SQUARE, 3);
    memset(fg->mask, 0, 9); fg->mask[4] = 1;
    memset(bg->mask, 0, 9);
    bg->mask[1] = bg->mask[3] = bg->mask[5] = bg->mask[7] = 1;
    Image *isolated = morph_hit_or_miss(noisy, fg, bg);

    int otsu = otsu_threshold(gray);
    Image *otsu_bin = image_threshold(gray, otsu);
    Components *otsu_comp = components_label(otsu_bin, 8);

    long fg_before = image_count_value(noisy, 255);
    long fg_opened = image_count_value(opened, 255);
    long hole_before = hole_pixels(opened);
    long hole_after = hole_pixels(closed);
    long skel_px = image_count_value(skeleton, 255);
    long isolated_px = image_count_value(isolated, 255);
    long tophat_px = image_count_value(tophat, 255);
    long blackhat_px = image_count_value(blackhat, 255);

    printf("image-morphology-lab demo (%dx%d synthetic scene)\n",
           SCENE_W, SCENE_H);
    printf("foreground pixels (noisy):        %ld\n", fg_before);
    printf("components before opening (8-conn): %d\n", before->count);
    printf("components after opening 3x3:       %d\n", after->count);
    printf("foreground pixels after opening:  %ld\n", fg_opened);
    printf("isolated salt pixels (hit-or-miss): %ld\n", isolated_px);
    printf("top-hat pixels (removed by opening): %ld\n", tophat_px);
    printf("ring hole pixels before closing:  %ld\n", hole_before);
    printf("ring hole pixels after closing 9x9: %ld\n", hole_after);
    printf("black-hat pixels (filled by closing): %ld\n", blackhat_px);
    printf("skeleton pixels (Zhang-Suen):     %ld\n", skel_px);
    printf("Otsu threshold (grayscale twin):  %d\n", otsu);
    printf("components after Otsu threshold:  %d\n", otsu_comp->count);
    printf("components after opening, by area:\n");
    for (int i = 0; i < after->count; i++) {
        const ComponentStats *s = &after->stats[i];
        printf("  #%d area=%ld bbox=(%d,%d)-(%d,%d) centroid=(%.1f,%.1f)\n",
               s->label, s->area, s->min_x, s->min_y, s->max_x, s->max_y,
               s->centroid_x, s->centroid_y);
    }

    int rc = 0;
    rc |= write_panel(noisy, out_dir, "original.pgm");
    rc |= write_panel(opened, out_dir, "opening.pgm");
    rc |= write_panel(closed, out_dir, "closing.pgm");
    rc |= write_panel(gradient, out_dir, "gradient.pgm");
    rc |= write_panel(skeleton, out_dir, "skeleton.pgm");
    rc |= write_panel(comp_gray, out_dir, "components.pgm");
    rc |= write_panel(gray, out_dir, "gray.pgm");
    rc |= write_panel(otsu_bin, out_dir, "otsu.pgm");
    rc |= write_panel(tophat, out_dir, "tophat.pgm");
    rc |= write_panel(blackhat, out_dir, "blackhat.pgm");

    char stats_path[512];
    snprintf(stats_path, sizeof stats_path, "%s/stats.txt", out_dir);
    FILE *sf = fopen(stats_path, "w");
    if (!sf) rc = 1;
    else {
        fprintf(sf, "width=%d\nheight=%d\n", SCENE_W, SCENE_H);
        fprintf(sf, "components_before=%d\n", before->count);
        fprintf(sf, "components_after=%d\n", after->count);
        fprintf(sf, "salt_pixels=%ld\n", isolated_px);
        fprintf(sf, "hole_before=%ld\nhole_after=%ld\n",
                hole_before, hole_after);
        fprintf(sf, "skeleton_pixels=%ld\n", skel_px);
        fprintf(sf, "otsu_threshold=%d\n", otsu);
        fclose(sf);
    }
    printf("panels written to %s/\n", out_dir);

    image_free(noisy); image_free(gray); image_free(opened);
    image_free(closed); image_free(gradient); image_free(tophat);
    image_free(blackhat); image_free(skeleton); image_free(comp_gray);
    image_free(isolated); image_free(otsu_bin);
    components_free(before); components_free(after);
    components_free(otsu_comp);
    se_free(sq3); se_free(sq9); se_free(fg); se_free(bg);
    return rc ? 1 : 0;
}
