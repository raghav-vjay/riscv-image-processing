/* Host-side unit tests for the pure C filters (written by Ighor Halmenschlager Reis). */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "filters.h"

static void test_negative(void)
{
    unsigned char src[] = {0, 127, 255, 10, 20, 30};
    unsigned char dst[sizeof src] = {0};
    const unsigned char expected[] = {255, 128, 0, 245, 235, 225};
    unsigned char *in = src, *out = dst;
    negative(&in, &out, 2, 1, 3);
    assert(memcmp(out, expected, sizeof expected) == 0);
}

static void test_grayscale(void)
{
    unsigned char src[] = {30, 60, 90, 255, 255, 0};
    unsigned char dst[sizeof src] = {0};
    const unsigned char expected[] = {60, 60, 60, 170, 170, 170};
    unsigned char *in = src, *out = dst;
    grayscale(&in, &out, 2, 1, 3);
    assert(memcmp(out, expected, sizeof expected) == 0);
}

static void test_gaussian_blur_3x3(void)
{
    unsigned char src[27] = {0}, dst[27] = {0}, expected[27] = {0};
    unsigned char *in = src, *out = dst;
    src[12] = src[13] = src[14] = 160;
    expected[12] = expected[13] = expected[14] = 40;
    gaussian_blur_3x3(&in, &out, 3, 3, 3);
    assert(memcmp(out, expected, sizeof expected) == 0);
}

static void test_threshold(void)
{
    unsigned char src[] = {126, 126, 126, 127, 127, 127};
    unsigned char dst[sizeof src] = {0};
    const unsigned char expected[] = {0, 0, 0, 255, 255, 255};
    unsigned char *in = src, *out = dst;
    threshold(&in, &out, 2, 1, 3, 127);
    assert(memcmp(out, expected, sizeof expected) == 0);
}

int main(void)
{
    test_negative();
    test_grayscale();
    test_gaussian_blur_3x3();
    test_threshold();
    puts("4 filter tests passed");
    return 0;
}
