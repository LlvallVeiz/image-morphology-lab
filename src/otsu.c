#include "morph.h"

/* Otsu (1979): choose t maximising between-class variance
 * w0*w1*(mu0-mu1)^2 over the 256-bin histogram. Ties keep the
 * smallest threshold. A constant image returns its own value. */
int otsu_threshold(const Image *img) {
    long hist[256] = {0};
    size_t total = (size_t)img->width * (size_t)img->height;
    for (size_t i = 0; i < total; i++) hist[img->data[i]]++;

    double sum_all = 0;
    for (int i = 0; i < 256; i++) sum_all += (double)i * (double)hist[i];

    double sum_bg = 0, best = -1;
    long weight_bg = 0;
    int best_t = 0;
    for (int t = 0; t < 256; t++) {
        weight_bg += hist[t];
        if (weight_bg == 0) continue;
        long weight_fg = (long)total - weight_bg;
        if (weight_fg == 0) break;
        sum_bg += (double)t * (double)hist[t];
        double mu_bg = sum_bg / (double)weight_bg;
        double mu_fg = (sum_all - sum_bg) / (double)weight_fg;
        double diff = mu_bg - mu_fg;
        double between = (double)weight_bg * (double)weight_fg * diff * diff;
        if (between > best) { best = between; best_t = t; }
    }
    if (best < 0) { /* constant image */
        for (int i = 0; i < 256; i++) if (hist[i]) return i;
    }
    return best_t;
}
