#include <math.h>

#define KERNEL_SIZE 5
#define SIGMA 1.0

#ifndef M_PI
#define M_PI 3.1415926589793
#endif

typedef unsigned char byte;

int get_loc(int x, int y, int c, int w, int chn){
    return x * w * chn + y * chn + c;
}

void generateGaussianKernel(double kernel[KERNEL_SIZE][KERNEL_SIZE]) {
    double sum = 0.0;
    int center = KERNEL_SIZE / 2;

    for (int i = 0; i < KERNEL_SIZE; i++) {
        for (int j = 0; j < KERNEL_SIZE; j++) {
            double x = i - center;
            double y = j - center;
            kernel[i][j] = exp(-(x*x + y*y) / (2 * SIGMA * SIGMA)) / (2 * M_PI * SIGMA * SIGMA);
            sum += kernel[i][j];
        }
    }

    for (int i = 0; i < KERNEL_SIZE; i++)
        for (int j = 0; j < KERNEL_SIZE; j++)
            kernel[i][j] /= sum;
}

void applyGaussianAndDownsample(byte* input, byte* output, int in_size, int out_size) {
    double kernel[KERNEL_SIZE][KERNEL_SIZE];
    generateGaussianKernel(kernel);
    
    const int CHANNELS = 3;
    int offset = KERNEL_SIZE / 2;

    for (int i = 0; i < out_size; i++) {
        for (int j = 0; j < out_size; j++) {
            for (int c = 0; c < CHANNELS; c++) {
                double sum = 0.0;
                for (int ki = -offset; ki <= offset; ki++) {
                    for (int kj = -offset; kj <= offset; kj++) {
                        int x = 2 * i + ki;
                        int y = 2 * j + kj;

                        // Spiegelrandbehandlung
                        if (x < 0) x = -x;
                        if (y < 0) y = -y;
                        if (x >= in_size) x = 2 * in_size - x - 1;
                        if (y >= in_size) y = 2 * in_size - y - 1;

                        int idx = (x * in_size + y) * CHANNELS + c;
                        sum += input[idx] * kernel[ki + offset][kj + offset];
                    }
                }
                int out_idx = (i * out_size + j) * CHANNELS + c;
                output[out_idx] = (byte)sum;
            }
        }
    }
}