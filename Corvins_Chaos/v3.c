#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <stdbool.h>

#define STB_IMAGE_IMPLEMENTATION
#include "../include/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../include/stb_image_write.h"

#define WIDTH 64
#define HEIGHT 64
#define LEVELS 3
#define NEIGHBORHOOD 5

typedef unsigned char byte;

byte input_pyramid[LEVELS][HEIGHT][WIDTH];
byte output_pyramid[LEVELS][HEIGHT][WIDTH];
byte noise[HEIGHT][WIDTH];

void downsample(byte src[HEIGHT][WIDTH], byte dst[HEIGHT][WIDTH]) {
    for (int y = 0; y < HEIGHT / 2; y++) {
        for (int x = 0; x < WIDTH / 2; x++) {
            int sum = 0;
            for (int dy = 0; dy < 2; dy++)
                for (int dx = 0; dx < 2; dx++)
                    sum += src[y * 2 + dy][x * 2 + dx];
            dst[y][x] = sum / 4;
        }
    }
}

void upsample(byte src[HEIGHT][WIDTH], byte dst[HEIGHT][WIDTH]) {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            dst[y][x] = src[y / 2][x / 2];
        }
    }
}

void build_pyramid(byte base[HEIGHT][WIDTH], byte pyramid[LEVELS][HEIGHT][WIDTH]) {
    memcpy(pyramid[0], base, sizeof(byte) * HEIGHT * WIDTH);
    for (int l = 1; l < LEVELS; l++) {
        downsample(pyramid[l - 1], pyramid[l]);
    }
}

void get_multires_neighborhood(int level, int y, int x, byte pyr[LEVELS][HEIGHT][WIDTH], byte *buf, int *len, bool use_symmetric) {
    int half = NEIGHBORHOOD / 2;
    int k = 0;

    if (use_symmetric) {
        for (int dy = -half; dy <= half; dy++) {
            for (int dx = -half; dx <= half; dx++) {
                int yy = (y + dy + HEIGHT) % HEIGHT;
                int xx = (x + dx + WIDTH) % WIDTH;
                buf[k++] = pyr[level][yy][xx];
            }
        }
    } else {
        for (int dy = -half; dy <= 0; dy++) {
            for (int dx = -half; dx <= half; dx++) {
                if (dy == 0 && dx >= 0) break;
                int yy = (y + dy + HEIGHT) % HEIGHT;
                int xx = (x + dx + WIDTH) % WIDTH;
                buf[k++] = pyr[level][yy][xx];
            }
        }
    }

    if (level + 1 < LEVELS) {
        int y2 = y / 2, x2 = x / 2;
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++) {
                int yy = (y2 + dy + HEIGHT) % HEIGHT;
                int xx = (x2 + dx + WIDTH) % WIDTH;
                buf[k++] = pyr[level + 1][yy][xx];
            }
    }
    *len = k;
}

int compare_neighborhoods(byte *a, byte *b, int size) {
    int diff = 0;
    for (int i = 0; i < size; i++) {
        int d = a[i] - b[i];
        diff += d * d;
    }
    return diff;
}

byte find_best_match(int level, int y, int x, bool use_symmetric) {
    byte target[100], cand[100];
    int t_len;
    get_multires_neighborhood(level, y, x, output_pyramid, target, &t_len, use_symmetric);

    int best_score = 1 << 30;
    byte best_val = 0;

    for (int yy = 0; yy < HEIGHT; yy++) {
        for (int xx = 0; xx < WIDTH; xx++) {
            int c_len;
            get_multires_neighborhood(level, yy, xx, input_pyramid, cand, &c_len, use_symmetric);
            if (c_len != t_len) continue;

            int score = compare_neighborhoods(target, cand, c_len);
            if (score < best_score) {
                best_score = score;
                best_val = input_pyramid[level][yy][xx];
            }
        }
    }
    return best_val;
}

void synthesize_level(int level, bool use_symmetric) {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            if (y < NEIGHBORHOOD / 2 || x < NEIGHBORHOOD / 2) {
                output_pyramid[level][y][x] = noise[y][x];
            } else {
                output_pyramid[level][y][x] = find_best_match(level, y, x, use_symmetric);
            }
        }
    }
}

void synthesize_multiresolution() {
    build_pyramid(input_pyramid[0], input_pyramid);
    build_pyramid(noise, output_pyramid);

    for (int level = LEVELS - 1; level >= 0; level--) {
        if (level != LEVELS - 1) {
            upsample(output_pyramid[level + 1], output_pyramid[level]);
        }
        synthesize_level(level, false);
    }

    for (int level = 0; level < LEVELS; level++) {
        synthesize_level(level, true);
    }
}

void generate_noise() {
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            noise[y][x] = rand() % 256;
}

int load_input_image(const char *filename, byte image[HEIGHT][WIDTH]) {
    int w, h, channels;
    unsigned char *data = stbi_load(filename, &w, &h, &channels, 1);

    if (!data) {
        fprintf(stderr, "Fehler beim Laden: %s\n", filename);
        return 0;
    }

    int y_offset = (h - HEIGHT) / 2;
    int x_offset = (w - WIDTH) / 2;
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            image[y][x] = data[(y + y_offset) * w + (x + x_offset)];

    stbi_image_free(data);
    return 1;
}

void save_png(byte image[HEIGHT][WIDTH], const char *filename) {
    byte *data = malloc(WIDTH * HEIGHT);
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            data[y * WIDTH + x] = image[y][x];

    stbi_write_png(filename, WIDTH, HEIGHT, 1, data, WIDTH);
    free(data);
}

int main() {
    if (!load_input_image("input/input1.jpg", input_pyramid[0])) {
        return 1;
    }

    generate_noise();
    synthesize_multiresolution();
    save_png(output_pyramid[0], "output.png");

    printf("Multiresolution-Synthese abgeschlossen.\n");
    return 0;
}
