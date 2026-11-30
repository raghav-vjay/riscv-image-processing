#include "image.h"

int pixel_index(int x, int y, int channel, int width, int channels)
{
    return (y * width + x) * channels + channel;
}