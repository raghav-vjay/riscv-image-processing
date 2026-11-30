#include "filters.h"
#include "image.h"
#include <math.h>

int convolution_3x3( unsigned char *input, int x, int y, int channel, int width, int channels, const int kernel[3][3] )
{
    int sum = 0;

    for (int ky = -1; ky <= 1; ky++) {

        for (int kx = -1; kx <= 1; kx++) {

            int index = pixel_index(x + kx, y + ky, channel, width, channels);

            int weight = kernel[ky + 1][kx + 1];

            sum += input[index] * weight;
        }
    }

    return sum;
}

int convolution_5x5( unsigned char *input, int x, int y, int channel, int width, int channels, const int kernel[5][5] )
{
    int sum = 0;

    for (int ky = -2; ky <= 2; ky++) {

        for (int kx = -2; kx <= 2; kx++) {

            int index = pixel_index(x + kx, y + ky, channel, width, channels);

            int weight = kernel[ky + 2][kx + 2];

            sum += input[index] * weight;
        }
    }

    return sum;
}

void negative(unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels) 
{

    unsigned char *input = *input_buffer;
    unsigned char *output = *output_buffer;

    int size = width * height * channels;

    for (int i = 0; i < size; i++)
    {
        output[i] = 255 - input[i];
    }
}

void grayscale( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels)
{
    unsigned char *input = *input_buffer;
    unsigned char *output = *output_buffer;

    for (int y = 0; y < height; y++) {

        for (int x = 0; x < width; x++) {

            int index = pixel_index(x, y, 0, width, channels);

            int gray = (input[index] + input[index + 1] + input[index + 2]) / 3;

            // set all rgb equal to the average
            output[index] = gray;
            output[index + 1] = gray;
            output[index + 2] = gray;
        }
    }
}

void gaussian_blur_3x3( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels )
{
    unsigned char *input = *input_buffer;
    unsigned char *output = *output_buffer;

    static const int kernel[3][3] = {
        {1, 2, 1},
        {2, 4, 2},
        {1, 2, 1}
    };

    // Copy the whole original image first.
    // This keeps the border pixels unchanged.
    int image_size = width * height * channels;

    for (int i = 0; i < image_size; i++) output[i] = input[i];

    // Ignore the outermost border because a 3x3 kernel
    // needs one neighboring pixel on every side.
    for (int y = 1; y < height - 1; y++) {

        for (int x = 1; x < width - 1; x++) {

            for (int channel = 0; channel < channels; channel++) {

                // Gaussian 3x3 filtered pixel part.
                int filtered_pxp = (convolution_3x3(input, x, y, channel, width, channels, kernel)) / 16;

                // Ensuring that there is no overflow.
                if (filtered_pxp < 0) {
                    filtered_pxp = 0;
                }

                if (filtered_pxp > 255) {
                    filtered_pxp = 255;
                }

                int index = pixel_index(x, y, channel, width, channels);

                output[index] = filtered_pxp;
            }
        }
    }
}

void gaussian_blur_5x5( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels )
{
    unsigned char *input = *input_buffer;
    unsigned char *output = *output_buffer;

    // The kernel is different from the standard to make the blur visibly stronger. (sum 159)
    static const int kernel[5][5] = {
    {2,  4,  5,  4, 2},
    {4,  9, 12,  9, 4},
    {5, 12, 15, 12, 5},
    {4,  9, 12,  9, 4},
    {2,  4,  5,  4, 2}
    };

    // Copy the whole original image first.
    // This keeps the border pixels unchanged.
    int image_size = width * height * channels;

    for (int i = 0; i < image_size; i++) output[i] = input[i];

    // Ignore the two outermost pixels because a 5x5 kernel
    // needs two neighboring pixels on every side.
    for (int y = 2; y < height - 2; y++) {

        for (int x = 2; x < width - 2; x++) {

            for (int channel = 0; channel < channels; channel++) {

                // Gaussian 5x5 filtered pixel part.
                int filtered_pxp = (convolution_5x5(input, x, y, channel, width, channels, kernel)) / 159;

                // Ensuring that there is no overflow.
                if (filtered_pxp < 0) {
                    filtered_pxp = 0;
                }

                if (filtered_pxp > 255) {
                    filtered_pxp = 255;
                }

                int index = pixel_index(x, y, channel, width, channels);

                output[index] = filtered_pxp;
            }
        }
    }
}

void sharpen_3x3( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels )
{
    unsigned char *input = *input_buffer;
    unsigned char *output = *output_buffer;

    static const int kernel[3][3] = {
        {0, -1,  0},
        {-1, 5, -1},
        {0, -1, 0}
    };

    // Copy the whole original image first.
    // This keeps the border pixels unchanged.
    int image_size = width * height * channels;

    for (int i = 0; i < image_size; i++) output[i] = input[i];

    // Ignore the outermost border because a 3x3 kernel
    // needs one neighboring pixel on every side.
    for (int y = 1; y < height - 1; y++) {

        for (int x = 1; x < width - 1; x++) {

            for (int channel = 0; channel < channels; channel++) {

                int filtered_pxp = (convolution_3x3(input, x, y, channel, width, channels, kernel));

                // Ensuring that there is no overflow.
                if (filtered_pxp < 0) {
                    filtered_pxp = 0;
                }

                if (filtered_pxp > 255) {
                    filtered_pxp = 255;
                }

                int index = pixel_index(x, y, channel, width, channels);

                output[index] = filtered_pxp;
            }
        }
    }
}

void sharpen_5x5( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels )
{
    unsigned char *input = *input_buffer;
    unsigned char *output = *output_buffer;
    
    static const int kernel[5][5] = {
    { 0,  0, -1,  0,  0},
    { 0, -1, -2, -1,  0},
    {-1, -2, 17, -2, -1},
    { 0, -1, -2, -1,  0},
    { 0,  0, -1,  0,  0}
    };

    // Copy the whole original image first.
    // This keeps the border pixels unchanged.
    int image_size = width * height * channels;

    for (int i = 0; i < image_size; i++) output[i] = input[i];

    // Ignore the two outermost pixels because a 5x5 kernel
    // needs two neighboring pixels on every side.
    for (int y = 2; y < height - 2; y++) {

        for (int x = 2; x < width - 2; x++) {

            for (int channel = 0; channel < channels; channel++) {

                
                int filtered_pxp = (convolution_5x5(input, x, y, channel, width, channels, kernel));

                // Ensuring that there is no overflow.
                if (filtered_pxp < 0) {
                    filtered_pxp = 0;
                }

                if (filtered_pxp > 255) {
                    filtered_pxp = 255;
                }

                int index = pixel_index(x, y, channel, width, channels);

                output[index] = filtered_pxp;
            }
        }
    }
}

void gray_emboss_3x3( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels)
{
    unsigned char *input = *input_buffer;
    unsigned char *output = *output_buffer;

    static const int kernel[3][3] = {
        {-2, -1,  0},
        {-1,  0,  1},
        { 0,  1,  2}
    };

    int image_size = width * height * channels;

    grayscale(&input, &output, width, height, channels);

    // swap pointers
    unsigned char *temp = input;
    input = output;
    output = temp;

    for (int i = 0; i < image_size; i++) output[i] = input[i];

    for (int y = 1; y < height - 1; y++) {

        for (int x = 1; x < width - 1; x++) {

            int filtered_pxp = convolution_3x3(input, x, y, 0, width, channels, kernel);

            filtered_pxp += 128;

            if (filtered_pxp < 0) {
                filtered_pxp = 0;
            }

            if (filtered_pxp > 255) {
                filtered_pxp = 255;
            }

            int index = pixel_index(x, y, 0, width, channels);

            output[index] = filtered_pxp;
            output[index + 1] = filtered_pxp;
            output[index + 2] = filtered_pxp;
        }
    }

    // store final results in the buffers
    *input_buffer = input;
    *output_buffer = output;
}

void gray_emboss_5x5( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels)
{
    unsigned char *input = *input_buffer;
    unsigned char *output = *output_buffer;

    static const int kernel[5][5] = {
    {-1, -1, -1, -1,  0},
    {-1, -1, -1,  0,  1},
    {-1, -1,  0,  1,  1},
    {-1,  0,  1,  1,  1},
    { 0,  1,  1,  1,  1}
    };

    int image_size = width * height * channels;

    grayscale(&input, &output, width, height, channels);

    // swap pointers
    unsigned char *temp = input;
    input = output;
    output = temp;

    for (int i = 0; i < image_size; i++) output[i] = input[i];

    for (int y = 2; y < height - 2; y++) {

        for (int x = 2; x < width - 2; x++) {

            int filtered_pxp = convolution_5x5(input, x, y, 0, width, channels, kernel);

            filtered_pxp += 128;

            if (filtered_pxp < 0) {
                filtered_pxp = 0;
            }

            if (filtered_pxp > 255) {
                filtered_pxp = 255;
            }

            int index = pixel_index(x, y, 0, width, channels);

            output[index] = filtered_pxp;
            output[index + 1] = filtered_pxp;
            output[index + 2] = filtered_pxp;
        }
    }

    // store final results in the buffers
    *input_buffer = input;
    *output_buffer = output;
}

void sobel_3x3(unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels)
{
    unsigned char *input = *input_buffer;
    unsigned char *output = *output_buffer;

    static const int sobel_x[3][3] = {
        {-1, 0, 1},
        {-2, 0, 2},
        {-1, 0, 1}
    };

    static const int sobel_y[3][3] = {
        {-1, -2, -1},
        { 0,  0,  0},
        { 1,  2,  1}
    };

    int image_size = width * height * channels;

    // Copy image so borders stay unchanged
    for (int i = 0; i < image_size; i++) {
        output[i] = input[i];
    }

    for (int y = 1; y < height - 1; y++) {

        for (int x = 1; x < width - 1; x++) {

            for (int c = 0; c < channels; c++) {

                int gx = convolution_3x3(input, x, y, c, width, channels, sobel_x);
                int gy = convolution_3x3(input, x, y, c, width, channels, sobel_y);

                if (gx < 0) gx = -gx;
                if (gy < 0) gy = -gy;

                int magnitude = gx + gy;

                if (magnitude > 255) magnitude = 255;

                int index = pixel_index(x, y, c, width, channels);

                output[index] = magnitude;
            }
        }
    }

    negative(&output, &input, width, height, channels);

    *input_buffer = output;
    *output_buffer = input;
}

void sobel_5x5(unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels)
{
    unsigned char *input = *input_buffer;
    unsigned char *output = *output_buffer;

    static const int sobel_x[5][5] = {
        {-1, -2,  0,  2,  1},
        {-4, -8,  0,  8,  4},
        {-6,-12,  0, 12,  6},
        {-4, -8,  0,  8,  4},
        {-1, -2,  0,  2,  1}
    };

    static const int sobel_y[5][5] = {
        {-1, -4, -6, -4, -1},
        {-2, -8,-12, -8, -2},
        { 0,  0,  0,  0,  0},
        { 2,  8, 12,  8,  2},
        { 1,  4,  6,  4,  1}
    };

    int image_size = width * height * channels;

    // Copy image so borders stay unchanged
    for (int i = 0; i < image_size; i++) {
        output[i] = input[i];
    }

    for (int y = 2; y < height - 2; y++) {

        for (int x = 2; x < width - 2; x++) {

            for (int c = 0; c < channels; c++) {

                int gx = convolution_5x5(input, x, y, c, width, channels, sobel_x);
                int gy = convolution_5x5(input, x, y, c, width, channels, sobel_y);

                if (gx < 0) gx = -gx;
                if (gy < 0) gy = -gy;

                int magnitude = gx + gy;

                if (magnitude > 255) magnitude = 255;

                int index = pixel_index(x, y, c, width, channels);

                output[index] = magnitude;
            }
        }
    }

    negative(&output, &input, width, height, channels);

    *input_buffer = output;
    *output_buffer = input;
}

void threshold( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels, int threshold_value)
{
    unsigned char *input = *input_buffer;
    unsigned char *output = *output_buffer;

    int image_size = width * height * channels;

    grayscale(&input, &output, width, height, channels);

    // swap pointers
    unsigned char *temp = input;
    input = output;
    output = temp;

    for (int i = 0; i < image_size; i++) output[i] = input[i];

    for (int i = 0; i < image_size; i += channels) {

        int value;

        if (input[i] >= threshold_value) {
            value = 255;
        }
        else {
            value = 0;
        }

        output[i] = value;
        output[i + 1] = value;
        output[i + 2] = value;
    }

    // store final results in the buffers
    *input_buffer = input;
    *output_buffer = output;
}

void auto_contrast( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels)
{
    unsigned char *input = *input_buffer;
    unsigned char *output = *output_buffer;

    int image_size = width * height * channels;

    int black_point = 30;
    int white_point = 225;

    for (int i = 0; i < image_size; i++) {

        int value = input[i];

        if (value <= black_point) {
            value = 0;
        }
        else if (value >= white_point) {
            value = 255;
        }
        else {
            value = ((value - black_point) * 255) / (white_point - black_point);
        }

        output[i] = value;
    }
}
