#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#include "../include/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../include/stb_image_write.h"

#include "libs/gauss.c"

typedef unsigned char byte;

#define INPUT_LEN 64
#define CHANNELS 3
#define LEVELS 4
#define NBH 13

byte* initialize(int outputSize);
byte* buildPyramid(byte* i, int img_len);
void buildNeighbourhood(byte* g, int l, int x, int y, int levelSize, int outputSize, byte* ns);
int match(byte* na, byte* ns, int l);
void savePyramidImageLevel(byte* g, int img_size, int l, char* s);
void saveTexture(byte* i, int img_size, const char* s);
int wrap(int idx, int size);

// Synthese

byte* textureSynthesis(byte* ia, int outputLen){
    int inputSize = INPUT_LEN * INPUT_LEN * CHANNELS;
    int outputSize = outputLen * outputLen * CHANNELS;
    byte* is = initialize(outputSize);
    byte* ga = buildPyramid(ia, INPUT_LEN);
    byte* gs = buildPyramid(is, outputLen);

    int input_level_offset = 0;
    int output_level_offset = 0;
    for (int lev = 0; lev < LEVELS - 1; lev++){
        input_level_offset += inputSize >> (lev << 1);
        output_level_offset += outputSize >> (lev << 1);
    }

    for (int l = LEVELS - 1; l >= 0; l--){
        printf("Level %d\n", l);
        int s_levelLen = outputLen >> l;
        int a_levelLen = INPUT_LEN >> l;
        int a_levelSize = a_levelLen * a_levelLen;

        // Alle Neighbourhoods im Vorfeld berechnen.
        int nbh = NBH - 2 * l;
        int offset = nbh >> 1;
        int offsetn = offset - 1;

        int len = 0;
        int current_fields = ((nbh * nbh) >> 1) + 1;
        if (l < LEVELS - 1){
            len = (current_fields + ((nbh - 2) * (nbh - 2))) * CHANNELS;
        }
        else{
            len = current_fields * CHANNELS;
        }

        int max_dif = len * 255 * 255;
        
        byte* nas = malloc(a_levelLen * a_levelLen * len);
        if (!nas){return NULL;}

        int nas_idx = 0;
        for (int xa = 0; xa < a_levelLen; xa++){
            for (int ya = 0; ya < a_levelLen; ya++){
                buildNeighbourhood(ga, l, xa, ya, a_levelLen, inputSize, &nas[nas_idx]);
                nas_idx += len;
            }
        }
        printf("\tbuilt neighbourhood\n");
        
        byte* ns = malloc(len);
        if(!ns){return NULL;}

        
        byte* ga_level = &ga[input_level_offset];
        byte* gs_level = &gs[output_level_offset];
        byte* gs_level_2;
        if (l < LEVELS - 1){
            gs_level_2 = &gs[output_level_offset + outputSize >> (l << 1)];
        }

        for (int xs = 0; xs < s_levelLen; xs++){
            for (int ys = 0; ys < s_levelLen; ys++){
                // buildNeighbourhood(byte* g, int l, int x, int y, int levelSize, int fst_levelSize, byte* n)
                // buildNeighbourhood(     gs,     l,    xs,    ys   , s_levelLen,        outputSize,      ns);

                int cnt = 0;
                int maxJ = offset;
                for (int i = -offset; i <= 0; i++){
                    if (i == 0){maxJ = 0;}
                    for (int j = -offset; j <= maxJ; j++){
                        int xg = wrap(xs + i, s_levelLen);
                        int yg = wrap(ys + j, s_levelLen);
                        
                        for (int c = 0; c < CHANNELS; c++){
                            ns[cnt] = gs_level[xg * s_levelLen * CHANNELS + yg * CHANNELS + c];
                            cnt++;
                        }
                    }
                }
                if (l < LEVELS - 1){
                    for (int i = -offsetn; i <= offsetn; i++){
                        for (int j = -offsetn; j <= offsetn; j++){
                            int xg = wrap(xs/2 + i, s_levelLen/2);
                            int yg = wrap(ys/2 + j, s_levelLen/2);
                            
                            for (int c = 0; c < CHANNELS; c++){
                                ns[cnt] = gs_level_2[xg * s_levelLen/2 * CHANNELS + yg * CHANNELS + c];
                                cnt++;
                            }
                        }
                    }
                }

                byte* na, *na1;

                int dst = max_dif;
                int dst1 = max_dif;
                int nas_idx = 0;
                int best_idx = 0;
                int best_idx1 = 0;
                for (int j = 0; j < a_levelSize; j+=2){
                    na = &nas[nas_idx];
                    na1 = &nas[nas_idx + len];
                    int newDst = 0;
                    int newDst1 = 0;

                    int i;
                    for (i = 0; i < len - 3; i+=2){
                        int dif0 = na[i] - ns[i];
                        int dif1 = na[i+1] - ns[i+1];
                        int dif2 = na1[i] - ns[i];
                        int dif3 = na[i+1] - ns[i+1];
                        newDst += dif0 * dif0 + dif1 * dif1;
                        newDst1 += dif2 * dif2 + dif3 * dif3;
                    }
                    for (; i < len; i++){
                        int dif = na[i] - ns[i];
                        int dif1 = na1[i] - ns[i];
                        newDst += dif * dif;
                        newDst1 += dif1 * dif1;
                    }
                    if (newDst < dst){
                        dst = newDst;
                        best_idx = j;
                    } 
                    if (newDst1 < dst1){
                        dst1 = newDst1;
                        best_idx1 = j+1;
                    } 
                    nas_idx += len << 1;
                }
                int base = output_level_offset + (xs * (outputLen >> l) + ys) * CHANNELS;
                int best_i = (dst < dst1) ? best_idx : best_idx1;
                for (int i = 0; i < CHANNELS - 1; i++){
                    gs[base + i] = ga_level[best_i * CHANNELS + i];
                }

            }
        }
        input_level_offset -= inputSize >> ((l-1) << 1);
        output_level_offset -= outputSize >> ((l-1) << 1);
        printf("\tsynthesized level\n");
    }

    memcpy(is, gs, outputSize);
    free(gs);
    free(ga);
    return is;
}

byte* initialize(int outputSize){
    byte* is = malloc(outputSize);
    if (!is) {
        fprintf(stderr, "Speicherzuweisung fehlgeschlagen (initialize)\n");
        exit(1);
    }
    for (int i = 0; i < outputSize; i++) {
        is[i] = (byte)(rand() & 255);
    }
    return is;
}

byte* buildPyramid(byte* i, int img_len) {
    int img_pxls = img_len * img_len;
    int img_size = img_pxls * CHANNELS;

    int pyramid_size = img_size;
    for (int l = 1; l < LEVELS; l++){
        pyramid_size += img_size >> (l << 1);
    }

    byte* g = malloc(pyramid_size);
    if (!g) {
        fprintf(stderr, "Speicherzuweisung fehlgeschlagen (buildPyramid)\n");
        exit(1);
    }

    memcpy(g, i, img_size);

    int offset_src = 0;
    int offset_dst = img_size;
    for (int l = 1; l < LEVELS; l++) {
        int prev_size = img_len >> (l - 1);
        int curr_size = prev_size >> 1;
    
        applyGaussianAndDownsample(&g[offset_src], &g[offset_dst], prev_size, curr_size);

        offset_src = offset_dst;
        offset_dst += img_size >> (l << 1);
    }

    return g;
}

void buildNeighbourhood(byte* g, int l, int x, int y, int levelSize, int fst_levelSize, byte* n){
    int nbh = NBH - 2 * l;
    int offset = nbh / 2;
    int level_offset = 0;
    for (int lev = 0; lev < l; lev++){
        level_offset += fst_levelSize >> (lev << 1);
    }
    byte* pnt = &g[level_offset];
    int bufferSize = 0;
    int current_fields = ((nbh * nbh) >> 1) + 1;
    if (l < LEVELS - 1){
        bufferSize = (current_fields + ((nbh - 2) * (nbh - 2))) * CHANNELS;
    }
    else{
        bufferSize = current_fields * CHANNELS;
    }
    int cnt = 0;
    int maxJ = offset;
    for (int i = -offset; i <= 0; i++){
        if (i == 0){maxJ = 0;}
        for (int j = -offset; j <= maxJ; j++){
            int xg = wrap(x + i, levelSize);
            int yg = wrap(y + j, levelSize);
            
            for (int c = 0; c < CHANNELS; c++){
                n[cnt] = pnt[xg * levelSize * CHANNELS + yg * CHANNELS + c];
                cnt++;
            }
        }
    }
    if (l < LEVELS - 1){
        int nbhn = nbh - 2;
        int offsetn = nbhn / 2;
        level_offset += fst_levelSize >> (l << 1); 
        byte* pntn = &g[level_offset];
        for (int i = -offsetn; i <= offsetn; i++){
            for (int j = -offsetn; j <= offsetn; j++){
                int xg = wrap(x/2 + i, levelSize/2);
                int yg = wrap(y/2 + j, levelSize/2);
                
                for (int c = 0; c < CHANNELS; c++){
                    n[cnt] = pntn[xg * levelSize/2 * CHANNELS + yg * CHANNELS + c];
                    cnt++;
                }
            }
        }
    }
}




// C-Hauptteil

int load_full_image_rgba(const char *filename, byte* image) {
    int w, h, channels;
    unsigned char *data = stbi_load(filename, &w, &h, &channels, CHANNELS);

    if (!data) {
        fprintf(stderr, "Fehler beim Laden: %s\n", filename);
        return 0;
    }

    if (w != INPUT_LEN || h != INPUT_LEN) {
        fprintf(stderr, "Falsche Bildgröße (%dx%d statt %dx%d)\n", w, h, INPUT_LEN, INPUT_LEN);
        stbi_image_free(data);
        return 0;
    }

    memcpy(image, data, INPUT_LEN * INPUT_LEN * CHANNELS);
    stbi_image_free(data);
    return 1;
}

void saveTexture(byte* i, int img_size, const char* s) {
    char filename[50];
    snprintf(filename, sizeof(filename), "output/%s.png", s);
    stbi_write_png(filename, img_size, img_size, CHANNELS, i, img_size * CHANNELS);
}

int wrap(int idx, int size){
    if (idx < 0){
        return idx + size;
    }
    else if (idx >= size){
        return idx - size;
    }
    else{
        return idx;
    }
}

int main(int argc, char *argv[]){
    int outputSize = (argc < 2) ? 64 : atoi(argv[1]);

    byte* ia = malloc(INPUT_LEN * INPUT_LEN * CHANNELS);
    if (!ia){
        fprintf(stderr, "Speicherzuweisung fehlgeschlagen (main)\n");
        return 1;
    }

    if (!load_full_image_rgba("input/muster.jpg", ia)) {
        free(ia);
        return 1;
    }

    byte *is = textureSynthesis(ia, outputSize);

    saveTexture(is, outputSize, "synthesized");

    free(ia);
    free(is);

    printf("Synthetisiert.\n");
    return 0;
}