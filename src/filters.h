#ifndef FILTER_H
#define FILTER_H

int convolution_3x3( unsigned char *input, int x, int y, int channel, int width, int channels, const int kernel[3][3] );

int convolution_5x5( unsigned char *input, int x, int y, int channel, int width, int channels, const int kernel[5][5] );

void negative(unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels);

void grayscale( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels);

void gaussian_blur_3x3( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels );

void gaussian_blur_5x5( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels );

void sharpen_3x3( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels );

void sharpen_5x5( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels );

void gray_emboss_3x3( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels );

void gray_emboss_5x5( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels);

void sobel_3x3( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels);

void sobel_5x5( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels);

void threshold( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels, int threshold_value);

void auto_contrast( unsigned char **input_buffer, unsigned char **output_buffer, int width, int height, int channels);

#endif