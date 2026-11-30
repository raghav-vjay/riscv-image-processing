/* host_demo.c - run the board's filters on a PC (portfolio demo harness).
 * Usage: host_demo in.rgb out.rgb WIDTH HEIGHT FILTER [FILTER ...]
 * FILTER numbers are the same as the board's switch values (see README). */
#include <stdio.h>
#include <stdlib.h>
#include "filters.h"

static void apply(int f, unsigned char **in, unsigned char **out, int w, int h)
{
    switch (f) {
        case 0:  gaussian_blur_3x3(in, out, w, h, 3); break;
        case 1:  sharpen_3x3(in, out, w, h, 3); break;
        case 2:  gray_emboss_3x3(in, out, w, h, 3); break;
        case 3:  sobel_3x3(in, out, w, h, 3); break;
        case 4:  gaussian_blur_5x5(in, out, w, h, 3); break;
        case 5:  sharpen_5x5(in, out, w, h, 3); break;
        case 6:  gray_emboss_5x5(in, out, w, h, 3); break;
        case 7:  sobel_5x5(in, out, w, h, 3); break;
        case 8:  negative(in, out, w, h, 3); break;
        case 9:  grayscale(in, out, w, h, 3); break;
        case 10: threshold(in, out, w, h, 3, 127); break;
        case 11: auto_contrast(in, out, w, h, 3); break;
        default: fprintf(stderr, "invalid filter %d\n", f); exit(1);
    }
}

int main(int argc, char **argv)
{
    if (argc < 6) { fprintf(stderr, "usage: %s in.rgb out.rgb W H FILTER...\n", argv[0]); return 1; }
    int w = atoi(argv[3]), h = atoi(argv[4]);
    size_t n = (size_t)w * h * 3;
    unsigned char *a = malloc(n), *b = malloc(n);
    FILE *fi = fopen(argv[1], "rb");
    if (!fi || fread(a, 1, n, fi) != n) { fprintf(stderr, "cannot read %s\n", argv[1]); return 1; }
    fclose(fi);
    unsigned char *in = a, *out = b, *t;
    for (int i = 5; i < argc; i++) {           /* same double-buffer swap as src/main.c */
        apply(atoi(argv[i]), &in, &out, w, h);
        t = in; in = out; out = t;
    }
    FILE *fo = fopen(argv[2], "wb");
    fwrite(in, 1, n, fo);
    fclose(fo);
    return 0;
}
