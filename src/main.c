#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "components.h"
#include "demo.h"
#include "image.h"
#include "morph.h"

static void usage(FILE *out) {
    fprintf(out,
        "morph - morphological image processing from scratch (C11)\n"
        "\n"
        "Usage:\n"
        "  morph <op> <in.pgm|in.pbm> <out.pgm|out.pbm> [--se SHAPE] [--size N]\n"
        "      op: erode dilate open close gradient tophat blackhat\n"
        "      SHAPE: square cross disk diamond   (default square, size 3)\n"
        "  morph skeleton <in> <out>\n"
        "  morph hitmiss <in> <out>     isolated foreground pixels\n"
        "  morph components <in> [--connectivity 4|8] [--threshold N]\n"
        "  morph otsu <in> [out]        print Otsu threshold, optional binary out\n"
        "  morph batch <in> <outdir>    write every operation as PGM into outdir\n"
        "  morph demo [outdir]          synthetic scene proof (default build/demo_out)\n"
        "  morph help\n");
}

typedef struct {
    SEShape shape;
    int size;
    int connectivity;
    int threshold; /* -1 = already binary */
} Options;

static int parse_options(int argc, char **argv, int start, Options *opt) {
    opt->shape = SE_SQUARE;
    opt->size = 3;
    opt->connectivity = 8;
    opt->threshold = -1;
    for (int i = start; i < argc; i++) {
        if (strcmp(argv[i], "--se") == 0 && i + 1 < argc) {
            if (se_parse_shape(argv[++i], &opt->shape) != 0) return -1;
        } else if (strcmp(argv[i], "--size") == 0 && i + 1 < argc) {
            opt->size = atoi(argv[++i]);
            if (opt->size < 1) return -1;
        } else if (strcmp(argv[i], "--connectivity") == 0 && i + 1 < argc) {
            opt->connectivity = atoi(argv[++i]);
            if (opt->connectivity != 4 && opt->connectivity != 8) return -1;
        } else if (strcmp(argv[i], "--threshold") == 0 && i + 1 < argc) {
            opt->threshold = atoi(argv[++i]);
        } else {
            return -1;
        }
    }
    return 0;
}

static Image *apply_op(const char *op, const Image *img, const StructElem *se) {
    if (strcmp(op, "erode") == 0) return morph_erode(img, se);
    if (strcmp(op, "dilate") == 0) return morph_dilate(img, se);
    if (strcmp(op, "open") == 0) return morph_open(img, se);
    if (strcmp(op, "close") == 0) return morph_close(img, se);
    if (strcmp(op, "gradient") == 0) return morph_gradient(img, se);
    if (strcmp(op, "tophat") == 0) return morph_tophat(img, se);
    if (strcmp(op, "blackhat") == 0) return morph_blackhat(img, se);
    return NULL;
}

static int is_morph_op(const char *op) {
    static const char *ops[] = {"erode", "dilate", "open", "close",
                                "gradient", "tophat", "blackhat"};
    for (size_t i = 0; i < sizeof ops / sizeof *ops; i++)
        if (strcmp(op, ops[i]) == 0) return 1;
    return 0;
}

static Image *load_or_die(const char *path) {
    Image *img = image_read(path);
    if (!img) fprintf(stderr, "error: cannot read %s (PGM P2/P5 or PBM P1/P4)\n", path);
    return img;
}

static int cmd_components(const char *path, const Options *opt) {
    Image *img = load_or_die(path);
    if (!img) return 1;
    Image *binary = img;
    if (opt->threshold >= 0) binary = image_threshold(img, opt->threshold);
    Components *c = components_label(binary, opt->connectivity);
    if (!c) { fprintf(stderr, "error: out of memory\n"); return 1; }
    printf("%s: %dx%d, %d component(s), %d-connectivity\n",
           path, img->width, img->height, c->count, opt->connectivity);
    printf("%-6s %-8s %-22s %s\n", "label", "area", "bbox", "centroid");
    for (int i = 0; i < c->count; i++) {
        const ComponentStats *s = &c->stats[i];
        char bbox[64];
        snprintf(bbox, sizeof bbox, "(%d,%d)-(%d,%d)",
                 s->min_x, s->min_y, s->max_x, s->max_y);
        printf("%-6d %-8ld %-22s (%.1f, %.1f)\n",
               s->label, s->area, bbox, s->centroid_x, s->centroid_y);
    }
    components_free(c);
    if (binary != img) image_free(binary);
    image_free(img);
    return 0;
}

static int cmd_batch(const char *path, const char *out_dir, const Options *opt) {
    Image *img = load_or_die(path);
    if (!img) return 1;
    mkdir(out_dir, 0777);
    StructElem *se = se_create(opt->shape, opt->size);
    static const char *ops[] = {"erode", "dilate", "open", "close",
                                "gradient", "tophat", "blackhat"};
    int rc = 0;
    for (size_t i = 0; i < sizeof ops / sizeof *ops; i++) {
        Image *out = apply_op(ops[i], img, se);
        char out_path[512];
        snprintf(out_path, sizeof out_path, "%s/%s.pgm", out_dir, ops[i]);
        if (!out || image_write_pgm(out, out_path, 1) != 0) rc = 1;
        else printf("wrote %s\n", out_path);
        image_free(out);
    }
    Image *binary = image_threshold(img, 127);
    Image *skel = morph_skeleton(binary);
    char skel_path[512];
    snprintf(skel_path, sizeof skel_path, "%s/skeleton.pgm", out_dir);
    if (!skel || image_write_pgm(skel, skel_path, 1) != 0) rc = 1;
    else printf("wrote %s\n", skel_path);
    image_free(skel);
    image_free(binary);
    se_free(se);
    image_free(img);
    return rc;
}

int main(int argc, char **argv) {
    if (argc < 2 || strcmp(argv[1], "help") == 0 ||
        strcmp(argv[1], "--help") == 0) {
        usage(argc < 2 ? stderr : stdout);
        return argc < 2 ? 1 : 0;
    }
    const char *cmd = argv[1];
    Options opt;

    if (strcmp(cmd, "demo") == 0)
        return demo_run(argc > 2 ? argv[2] : "build/demo_out");

    if (is_morph_op(cmd)) {
        if (argc < 4 || parse_options(argc, argv, 4, &opt) != 0) {
            usage(stderr); return 1;
        }
        Image *img = load_or_die(argv[2]);
        if (!img) return 1;
        StructElem *se = se_create(opt.shape, opt.size);
        Image *out = apply_op(cmd, img, se);
        int rc = (!out || image_write(out, argv[3]) != 0) ? 1 : 0;
        if (rc) fprintf(stderr, "error: cannot write %s\n", argv[3]);
        else printf("%s (%s %dx%d) %s -> %s\n", cmd,
                    se_shape_name(opt.shape), se->width, se->height,
                    argv[2], argv[3]);
        image_free(out); se_free(se); image_free(img);
        return rc;
    }

    if (strcmp(cmd, "skeleton") == 0 || strcmp(cmd, "hitmiss") == 0) {
        if (argc < 4) { usage(stderr); return 1; }
        Image *img = load_or_die(argv[2]);
        if (!img) return 1;
        Image *binary = image_threshold(img, 127);
        Image *out;
        if (strcmp(cmd, "skeleton") == 0) {
            out = morph_skeleton(binary);
        } else {
            StructElem *fg = se_create(SE_SQUARE, 3);
            StructElem *bg = se_create(SE_SQUARE, 3);
            memset(fg->mask, 0, 9); fg->mask[4] = 1;
            memset(bg->mask, 0, 9);
            bg->mask[1] = bg->mask[3] = bg->mask[5] = bg->mask[7] = 1;
            out = morph_hit_or_miss(binary, fg, bg);
            se_free(fg); se_free(bg);
        }
        int rc = (!out || image_write(out, argv[3]) != 0) ? 1 : 0;
        if (!rc) printf("%s %s -> %s (%ld foreground pixels)\n", cmd,
                        argv[2], argv[3], image_count_value(out, 255));
        image_free(out); image_free(binary); image_free(img);
        return rc;
    }

    if (strcmp(cmd, "components") == 0) {
        if (argc < 3 || parse_options(argc, argv, 3, &opt) != 0) {
            usage(stderr); return 1;
        }
        return cmd_components(argv[2], &opt);
    }

    if (strcmp(cmd, "otsu") == 0) {
        if (argc < 3) { usage(stderr); return 1; }
        Image *img = load_or_die(argv[2]);
        if (!img) return 1;
        int t = otsu_threshold(img);
        printf("Otsu threshold for %s: %d\n", argv[2], t);
        int rc = 0;
        if (argc > 3) {
            Image *binary = image_threshold(img, t);
            rc = image_write(binary, argv[3]) != 0;
            if (!rc) printf("wrote binary image to %s\n", argv[3]);
            image_free(binary);
        }
        image_free(img);
        return rc;
    }

    if (strcmp(cmd, "batch") == 0) {
        if (argc < 4 || parse_options(argc, argv, 4, &opt) != 0) {
            usage(stderr); return 1;
        }
        return cmd_batch(argv[2], argv[3], &opt);
    }

    fprintf(stderr, "error: unknown command '%s'\n", cmd);
    usage(stderr);
    return 1;
}
