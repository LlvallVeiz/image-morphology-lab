#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "components.h"
#include "demo.h"
#include "image.h"
#include "morph.h"

static int checks = 0, failures = 0;
#define CHECK(cond, msg) do { \
    checks++; \
    if (!(cond)) { failures++; printf("FAIL: %s (line %d)\n", msg, __LINE__); } \
} while (0)

static Image *from_rows(int w, int h, const char **rows) {
    Image *img = image_create(w, h);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            image_set(img, x, y, rows[y][x] == '#' ? 255 : 0);
    return img;
}

static void test_hand_computed(void) {
    /* 3x3 block centred in 5x5 */
    const char *rows[] = {".....", ".###.", ".###.", ".###.", "....."};
    Image *img = from_rows(5, 5, rows);
    StructElem *sq3 = se_create(SE_SQUARE, 3);

    Image *eroded = morph_erode(img, sq3);
    CHECK(image_count_value(eroded, 255) == 1, "erosion of 3x3 block = 1 px");
    CHECK(image_get(eroded, 2, 2) == 255, "erosion keeps only the centre");

    Image *dilated = morph_dilate(img, sq3);
    CHECK(image_count_value(dilated, 255) == 25,
          "dilation of 3x3 block fills 5x5");

    /* single pixel dilated by a cross = plus shape of 5 */
    const char *dot[] = {".....", ".....", "..#..", ".....", "....."};
    Image *single = from_rows(5, 5, dot);
    StructElem *cross3 = se_create(SE_CROSS, 3);
    Image *plus = morph_dilate(single, cross3);
    CHECK(image_count_value(plus, 255) == 5, "cross dilation = 5 px");
    CHECK(image_get(plus, 2, 1) == 255 && image_get(plus, 1, 1) == 0,
          "cross dilation has no diagonal arms");
    Image *gone = morph_erode(single, sq3);
    CHECK(image_count_value(gone, 255) == 0, "erosion removes single pixel");

    /* grayscale: erosion = window min, dilation = window max */
    Image *gray = image_create(3, 3);
    uint8_t vals[] = {10, 20, 30, 40, 200, 60, 70, 80, 90};
    memcpy(gray->data, vals, 9);
    Image *g_erode = morph_erode(gray, sq3);
    Image *g_dilate = morph_dilate(gray, sq3);
    CHECK(image_get(g_erode, 1, 1) == 10, "grayscale erosion centre = min");
    CHECK(image_get(g_dilate, 1, 1) == 200, "grayscale dilation centre = max");

    image_free(img); image_free(eroded); image_free(dilated);
    image_free(single); image_free(plus); image_free(gone);
    image_free(gray); image_free(g_erode); image_free(g_dilate);
    se_free(sq3); se_free(cross3);
}

static void test_se_shapes(void) {
    StructElem *se;
    se = se_create(SE_SQUARE, 3);  CHECK(se_count(se) == 9,  "square3 = 9");  se_free(se);
    se = se_create(SE_CROSS, 3);   CHECK(se_count(se) == 5,  "cross3 = 5");   se_free(se);
    se = se_create(SE_CROSS, 5);   CHECK(se_count(se) == 9,  "cross5 = 9");   se_free(se);
    se = se_create(SE_DISK, 5);    CHECK(se_count(se) == 13, "disk5 = 13");   se_free(se);
    se = se_create(SE_DIAMOND, 5); CHECK(se_count(se) == 13, "diamond5 = 13"); se_free(se);
    se = se_create(SE_DISK, 3);    CHECK(se_count(se) == 5,  "disk3 = 5");    se_free(se);
    se = se_create(SE_SQUARE, 4);  CHECK(se->width == 5, "even size forced odd"); se_free(se);
}

static Image *pattern_image(void) {
    Image *img = image_create(24, 18);
    unsigned s = 999;
    for (int i = 0; i < 24 * 18; i++) {
        s = s * 1664525u + 1013904223u;
        img->data[i] = (uint8_t)((s >> 24) & 0xFF);
    }
    return img;
}

static void test_duality_and_idempotence(void) {
    Image *img = pattern_image();
    StructElem *disk5 = se_create(SE_DISK, 5);

    /* duality: erode(A) = complement(dilate(complement(A))) */
    Image *comp = image_complement(img);
    Image *dil_comp = morph_dilate(comp, disk5);
    Image *dual = image_complement(dil_comp);
    Image *eroded = morph_erode(img, disk5);
    CHECK(image_equal(eroded, dual), "erosion/dilation duality");

    /* opening and closing are idempotent */
    Image *opened = morph_open(img, disk5);
    Image *opened2 = morph_open(opened, disk5);
    CHECK(image_equal(opened, opened2), "opening is idempotent");
    Image *closed = morph_close(img, disk5);
    Image *closed2 = morph_close(closed, disk5);
    CHECK(image_equal(closed, closed2), "closing is idempotent");

    /* opening <= original <= closing, pointwise */
    int anti = 1, ext = 1;
    for (int i = 0; i < img->width * img->height; i++) {
        if (opened->data[i] > img->data[i]) anti = 0;
        if (closed->data[i] < img->data[i]) ext = 0;
    }
    CHECK(anti, "opening is anti-extensive");
    CHECK(ext, "closing is extensive");

    image_free(img); image_free(comp); image_free(dil_comp);
    image_free(dual); image_free(eroded); image_free(opened);
    image_free(opened2); image_free(closed); image_free(closed2);
    se_free(disk5);
}

static void test_otsu(void) {
    Image *img = image_create(20, 10);
    for (int i = 0; i < 200; i++) img->data[i] = i < 100 ? 30 : 200;
    CHECK(otsu_threshold(img) == 30, "Otsu bimodal 30/200 -> 30");
    Image *binary = image_threshold(img, otsu_threshold(img));
    CHECK(image_count_value(binary, 255) == 100, "Otsu splits classes evenly");
    image_fill(img, 128);
    CHECK(otsu_threshold(img) == 128, "Otsu constant image -> its value");
    image_free(img); image_free(binary);
}

static void test_components(void) {
    const char *rows[] = {
        "##....#.",
        "##....#.",
        "........",
        "...#....",
        "....#...",
    };
    Image *img = from_rows(8, 5, rows);
    Components *c8 = components_label(img, 8);
    /* diagonal pair merges under 8-connectivity: 3 components */
    CHECK(c8->count == 3, "8-connectivity component count");
    CHECK(c8->stats[0].area == 4, "first component area");
    CHECK(c8->stats[0].min_x == 0 && c8->stats[0].max_x == 1 &&
          c8->stats[0].min_y == 0 && c8->stats[0].max_y == 1,
          "first component bbox");
    CHECK(fabs(c8->stats[0].centroid_x - 0.5) < 1e-9 &&
          fabs(c8->stats[0].centroid_y - 0.5) < 1e-9,
          "first component centroid");
    Components *c4 = components_label(img, 4);
    CHECK(c4->count == 4, "4-connectivity splits the diagonal pair");

    Image *empty = image_create(4, 4);
    Components *ce = components_label(empty, 8);
    CHECK(ce->count == 0, "empty image has no components");

    components_free(c8); components_free(c4); components_free(ce);
    image_free(img); image_free(empty);
}

static void test_hitmiss_skeleton_gradient(void) {
    const char *rows[] = {
        ".......",
        ".###...",
        ".###.#.",
        ".###...",
        ".......",
    };
    Image *img = from_rows(7, 5, rows);
    StructElem *fg = se_create(SE_SQUARE, 3);
    StructElem *bg = se_create(SE_SQUARE, 3);
    memset(fg->mask, 0, 9); fg->mask[4] = 1;
    memset(bg->mask, 0, 9);
    bg->mask[1] = bg->mask[3] = bg->mask[5] = bg->mask[7] = 1;
    Image *hits = morph_hit_or_miss(img, fg, bg);
    CHECK(image_count_value(hits, 255) == 1, "hit-or-miss finds isolated px");
    CHECK(image_get(hits, 5, 2) == 255, "hit-or-miss location");

    /* a 1-px line is its own skeleton */
    const char *line[] = {".....", ".....", ".###.", ".....", "....."};
    Image *line_img = from_rows(5, 5, line);
    Image *line_skel = morph_skeleton(line_img);
    CHECK(image_equal(line_img, line_skel), "thin line skeleton = itself");

    /* solid 9x9 block thins to a small skeleton inside it */
    Image *block = image_create(13, 13);
    for (int y = 2; y <= 10; y++)
        for (int x = 2; x <= 10; x++) image_set(block, x, y, 255);
    Image *skel = morph_skeleton(block);
    long skel_px = image_count_value(skel, 255);
    CHECK(skel_px > 0 && skel_px < 81, "block skeleton is much thinner");
    Components *sc = components_label(skel, 8);
    CHECK(sc->count == 1, "block skeleton stays connected");

    /* morphological gradient of a step edge is a band at the edge */
    Image *step = image_create(10, 6);
    for (int y = 0; y < 6; y++)
        for (int x = 5; x < 10; x++) image_set(step, x, y, 255);
    StructElem *sq3 = se_create(SE_SQUARE, 3);
    Image *grad = morph_gradient(step, sq3);
    CHECK(image_get(grad, 4, 3) == 255 && image_get(grad, 5, 3) == 255,
          "gradient marks both sides of the edge");
    CHECK(image_get(grad, 0, 3) == 0 && image_get(grad, 9, 3) == 0,
          "gradient is zero away from the edge");

    components_free(sc);
    image_free(img); image_free(hits); image_free(line_img);
    image_free(line_skel); image_free(block); image_free(skel);
    image_free(step); image_free(grad);
    se_free(fg); se_free(bg); se_free(sq3);
}

static void test_io_roundtrip(void) {
    Image *img = pattern_image();
    CHECK(image_write_pgm(img, "build/test_roundtrip_p5.pgm", 1) == 0,
          "write P5");
    Image *back = image_read_pgm("build/test_roundtrip_p5.pgm");
    CHECK(back && image_equal(img, back), "P5 roundtrip");
    image_free(back);
    CHECK(image_write_pgm(img, "build/test_roundtrip_p2.pgm", 0) == 0,
          "write P2");
    back = image_read_pgm("build/test_roundtrip_p2.pgm");
    CHECK(back && image_equal(img, back), "P2 roundtrip");
    image_free(back);

    const char *rows[] = {"#.#.", ".#.#", "##.."};
    Image *bin = from_rows(4, 3, rows);
    CHECK(image_write_pbm(bin, "build/test_roundtrip_p4.pbm", 1) == 0,
          "write P4");
    back = image_read_pbm("build/test_roundtrip_p4.pbm");
    CHECK(back && image_equal(bin, back), "P4 roundtrip");
    image_free(back);
    CHECK(image_write_pbm(bin, "build/test_roundtrip_p1.pbm", 0) == 0,
          "write P1");
    back = image_read_pbm("build/test_roundtrip_p1.pbm");
    CHECK(back && image_equal(bin, back), "P1 roundtrip");
    image_free(back);
    image_free(img); image_free(bin);
}

static void test_demo_scene(void) {
    Image *gray = NULL;
    Image *noisy = demo_make_synthetic(&gray);
    StructElem *sq3 = se_create(SE_SQUARE, 3);
    Image *opened = morph_open(noisy, sq3);
    Components *before = components_label(noisy, 8);
    Components *after = components_label(opened, 8);
    CHECK(after->count == 4, "demo: 4 shapes survive opening");
    CHECK(before->count > 40, "demo: salt noise adds many components");
    int t = otsu_threshold(gray);
    CHECK(t >= 40 && t < 200, "demo: Otsu threshold between bg and fg");
    components_free(before); components_free(after);
    image_free(noisy); image_free(gray); image_free(opened);
    se_free(sq3);
}

int main(void) {
    test_hand_computed();
    test_se_shapes();
    test_duality_and_idempotence();
    test_otsu();
    test_components();
    test_hitmiss_skeleton_gradient();
    test_io_roundtrip();
    test_demo_scene();
    printf("%d checks, %d failure(s)\n", checks, failures);
    if (failures == 0) printf("ALL TESTS PASSED\n");
    return failures ? 1 : 0;
}
