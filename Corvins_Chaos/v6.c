#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#include "../include/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../include/stb_image_write.h"

typedef unsigned char byte;

#define WIDTH_INPUT 64
#define HEIGHT_INPUT 64
#define CHANNELS 3
#define LEVELS 4

void textureSynthesis(){

}

byte* initailize(output_size){
    byte is[output_size][output_size];
    for (int i = 0; i < output_size; i++){
        for (int j = 0; j < output_size; j++){
            is[i][j] = (byte) (rand() % 256);
        }
    }
    return &is;
}

int load_full_image_rgba(const char *filename, byte image) {
    int w, h, channels;
    unsigned char *data = stbi_load(filename, &w, &h, &channels, CHANNELS); // Lade als RGBA

    if (!data) {
        fprintf(stderr, "Fehler beim Laden: %s\n", filename);
        return 0;
    }

    memcpy(image, data, HEIGHT_INPUT * WIDTH_INPUT * CHANNELS);

    stbi_image_free(data);
    return 1;
}

int main(int argc, char *argv[]){
    int output_size = argv[1];
    byte input_pyramid[HEIGHT_INPUT][WIDTH_INPUT][CHANNELS * LEVELS];
    if (!load_full_image_rgba("input1.jpg", input_pyramid)) {
        return 1;
    }
}