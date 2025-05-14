#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#include "../include/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../include/stb_image_write.h"

#include "libs/gauss.c"

typedef unsigned char byte;

typedef struct TSVQNode {
    int dimension;
    byte* centroid;
    struct TSVQNode* lower;
    struct TSVQNode* higher;
} TSVQNode;

#define INPUT_LEN 64
#define CHANNELS 3
#define LEVELS 4
#define NBH 13
#define TSVQ 0
#define VAR_TH 10

byte* initialize(int outputSize);
byte* buildPyramid(byte* i, int img_size);
byte* findBestMatch(byte* ga, byte* gs, int l, int xs, int ys, int outputLen);
byte* buildNeighbourhood(byte* g, int l, int x, int y, int levelSize, int outputSize);
int match(byte* na, byte* ns, int l);
void reconPyramide(byte* is, byte* gs, int outputSize);
void savePyramidImageLevel(byte* g, int img_size, int l, char* s);
void saveTexture(byte* i, int img_size, const char* s);
int wrap(int idx, int size);
TSVQNode** buildTSVQPyramide(byte* ga, int outputLen);
TSVQNode* buildTSVQLevel(byte* ga, int level, int outputLen);
TSVQNode* buildTSVQTree(byte* nbhs, int* idc, int num_idc, int nbhSize, TSVQNode* parent);
byte* findBestTSVQMatch(TSVQNode** baeume, byte* ga, byte* gs, int l, int xs, int ys, int outputLen);
int matchTSVQ(TSVQNode* node, byte* ns, int len);
void freeBaum(TSVQNode** tree);
double mean(byte* nbhs, int* idc, int num_idc, int dim, int nbhSize);
double var(byte* nbhs, int* idc, int num_idc, int dim, int nbhSize, double mean);

// Synthese

byte* textureSynthesis(byte* ia, int outputLen){
    byte* is = initialize(outputLen);
    byte* ga = buildPyramid(ia, INPUT_LEN);
    // TSVQNode** baeume;
    // if(TSVQ){
        // baeume = buildTSVQPyramide(ga, outputLen);
    // }
    byte* gs = buildPyramid(is, outputLen);
    int outputSize = outputLen * outputLen * CHANNELS;

    for (int l = LEVELS - 1; l >= 0; l--){
        printf("Level %d\n", l);
        int s_levelSize = outputLen >> l;
        byte* g = &gs[l * outputSize];
        for (int xs = 0; xs < s_levelSize; xs++){
            for (int ys = 0; ys < s_levelSize; ys++){
                byte* c;
                // if(TSVQ){
                    // c = findBestTSVQMatch(baeume, ga, gs, l, xs, ys, outputLen);
                // }
                // else{
                    c = findBestMatch(ga, gs, l, xs, ys, outputLen);
                // }
                int pixel = l * outputSize + xs * s_levelSize * CHANNELS + ys * CHANNELS;
                g[(xs * s_levelSize + ys) * CHANNELS + 0] = c[0];
                g[(xs * s_levelSize + ys) * CHANNELS + 1] = c[1];
                g[(xs * s_levelSize + ys) * CHANNELS + 2] = c[2];
                free(c);
            }
        }
    }
    reconPyramide(is, gs, outputLen);
    free(gs);
    free(ga);
    // if(TSVQ){
        // freeBaum(baeume);
    // }
    return is;
}


byte* initialize(int outputSize){
    byte* is = malloc(outputSize * outputSize * CHANNELS);
    if (!is) {
        fprintf(stderr, "Speicherzuweisung fehlgeschlagen (initialize)\n");
        exit(1);
    }
    for (int i = 0; i < outputSize * outputSize * CHANNELS; i++) {
        is[i] = (byte)(rand() % 256);
    }
    return is;
}

byte* buildPyramid(byte* i, int img_size) {
    byte* g = malloc(LEVELS * img_size * img_size * CHANNELS);
    if (!g) {
        fprintf(stderr, "Speicherzuweisung fehlgeschlagen (buildPyramid)\n");
        exit(1);
    }

    int level_stride = img_size * img_size * CHANNELS;
    memcpy(&g[0], i, level_stride);

    for (int l = 1; l < LEVELS; l++) {
        int prev_size = img_size >> (l - 1);
        int curr_size = prev_size >> 1;
    
        int offset_src = (l - 1) * level_stride;
        int offset_dst = l * level_stride;
    
        applyGaussianAndDownsample(&g[offset_src], &g[offset_dst], prev_size, curr_size);
    }

    return g;
}

byte* findBestMatch(byte* ga, byte* gs, int l, int xs, int ys, int outputLen){
    byte* c = malloc(3);
    if(!c){ return NULL; }
    int nbh = NBH - 2 * l;
    int a_levelSize = INPUT_LEN >> l;
    int s_levelSize = outputLen >> l;
    int inputSize = INPUT_LEN * INPUT_LEN * CHANNELS;
    int outputSize = outputLen * outputLen * CHANNELS;
    byte* ns = buildNeighbourhood(gs, l, xs, ys, s_levelSize, outputSize);
    byte* na_best = buildNeighbourhood(ga, l, 0, 0, a_levelSize, inputSize);
    byte* pnt = &ga[l * inputSize];
    c[0] = pnt[0]; c[1] = pnt[1]; c[2] = pnt[2];

    int len = 0;
    int current_fields = nbh * nbh / 2 + 1;
    if (l < LEVELS - 1){
        len = (current_fields + ((nbh - 2) * (nbh - 2))) * CHANNELS;
    }
    else{
        len = current_fields * CHANNELS;
    }

    int dst = match(na_best, ns, len);
    for (int xa = 0; xa < a_levelSize; xa++){
        for (int ya = 0; ya < a_levelSize; ya++){
            byte* na = buildNeighbourhood(ga, l, xa, ya, a_levelSize, inputSize);
            int newDst = match(na, ns, len);
            if (newDst < dst){
                dst = newDst;
                int idx = xa * a_levelSize * CHANNELS + ya * CHANNELS;
                c[0] = pnt[idx]; c[1] = pnt[idx+1]; c[2] = pnt[idx+2];
                free(na_best);
                na_best = na;
            } else {
                free(na);
            }
        }
    }

    free(ns);
    free(na_best);
    return c;
}

byte* findBestTSVQMatch(TSVQNode** baeume, byte* ga, byte* gs, int l, int xs, int ys, int outputLen){
    byte* c = malloc(3);
    if(!c){ return NULL; }
    int nbh = NBH - 2 * l;
    int a_levelSize = INPUT_LEN >> l;
    int s_levelSize = outputLen >> l;
    int inputSize = INPUT_LEN * INPUT_LEN * CHANNELS;
    int outputSize = outputLen * outputLen * CHANNELS;
    
    byte* ns = buildNeighbourhood(gs, l, xs, ys, s_levelSize, outputSize);
    
    byte* pnt = &ga[l * inputSize];
    TSVQNode* baum = baeume[l];
    int len = 0;
    int current_fields = nbh * nbh / 2 + 1;
    if (l < LEVELS - 1){
        len = (current_fields + ((nbh - 2) * (nbh - 2))) * CHANNELS;
    }
    else{
        len = current_fields * CHANNELS;
    }
    
    int node_idx = matchTSVQ(baum, ns, len);
    int x = node_idx / s_levelSize;
    int y = node_idx % s_levelSize;

    c[0] = pnt[x * s_levelSize * CHANNELS + y * CHANNELS];
    c[1] = pnt[x * s_levelSize * CHANNELS + y * CHANNELS + 1];
    c[2] = pnt[x * s_levelSize * CHANNELS + y * CHANNELS + 2];

    free(ns);
    return c;
}

byte* buildNeighbourhood(byte* g, int l, int x, int y, int levelSize, int fst_levelSize){
    int nbh = NBH - 2 * l;
    int offset = nbh / 2;
    byte* pnt = &g[l * fst_levelSize];
    int bufferSize = 0;
    int current_fields = nbh * nbh / 2 + 1;
    if (l < LEVELS - 1){
        bufferSize = (current_fields + ((nbh - 2) * (nbh - 2))) * CHANNELS;
    }
    else{
        bufferSize = current_fields * CHANNELS;
    }
    byte* n = malloc(bufferSize);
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
        byte* pntn = &g[(l + 1) * fst_levelSize];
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
    return n;
}

int match(byte* na, byte* ns, int len){
    int dist = 0;
    for (int i = 0; i < len; i++){
        int dif = na[i] - ns[i];
        dist += dif * dif;
    }
    return dist;
}

int matchTSVQ(TSVQNode* node, byte* ns, int len){
    int cnt = 0;
    while (node->lower && node->higher){
        fflush(stdout);
        int dst_lo = match(node->lower->centroid, ns, len);
        int dst_hi = match(node->higher->centroid, ns, len);
        if(dst_lo < dst_hi){
            node = node->lower;
        }
        else{
            node = node->higher;
        }
    }
    return node->dimension;
}

void reconPyramide(byte* is, byte* gs, int outputSize){
    memcpy(is, gs, outputSize * outputSize * CHANNELS);
}

TSVQNode** buildTSVQPyramide(byte* ga, int outputLen){
    TSVQNode** baeume = (TSVQNode**) malloc(LEVELS * sizeof(TSVQNode*));
    if(!baeume){return NULL;}
    
    for (int l = 0; l < LEVELS; l++){
        baeume[l] = buildTSVQLevel(ga, l, outputLen);
    }
    return baeume;
}

TSVQNode* buildTSVQLevel(byte* ga, int level, int outputLen){
    int levelLen = INPUT_LEN >> level;
    int full_level = levelLen * levelLen;

    int nbh = NBH - 2 * level;
    int nbhSize = 0;
    int current_fields = nbh * nbh / 2 + 1;
    if (level < LEVELS - 1){
        nbhSize = (current_fields + ((nbh - 2) * (nbh - 2))) * CHANNELS;
    }
    else{
        nbhSize = current_fields * CHANNELS;
    }
    byte* nbhs = malloc(full_level * nbhSize);
    if(!nbhs){return NULL;}

    int a_levelSize = INPUT_LEN >> level;
    int s_levelSize = outputLen >> level;
    int inputSize = INPUT_LEN * INPUT_LEN * CHANNELS;
    int outputSize = outputLen * outputLen * CHANNELS;
    
    for (int x = 0; x < levelLen; x++){
        for (int y = 0; y < levelLen; y++){
            byte* nbh = buildNeighbourhood(ga, level, x, y, a_levelSize, inputSize);
            for (int d = 0; d < nbhSize; d++){
                nbhs[(x * levelLen + y) * nbhSize + d] = nbh[d];
            }
            free(nbh);
        }
    }
    
    int* idc = malloc(full_level * sizeof(int));
    if(!idc){return NULL;}
    for (int i = 0; i < full_level; i++)
    {
        idc[i] = i;
    }
    
    TSVQNode* tree = buildTSVQTree(nbhs, idc, full_level, nbhSize, NULL);

    free(idc);
    free(nbhs);
    return tree;
}

TSVQNode* buildTSVQTree(byte* nbhs, int* idc, int num_idc, int nbhSize, TSVQNode* parent){
    byte* centre = (byte*) malloc(nbhSize);
    if(!centre){return NULL;}
    int dim = 0;
    double mean_dim = 0;
    double var_max = 0;
    for (int d = 0; d < nbhSize; d++){
        double curr_mean = mean(nbhs, idc, num_idc, d, nbhSize);
        centre[d] = curr_mean;
        double curr_var = var(nbhs, idc, num_idc, d, nbhSize, curr_mean);
        if (curr_var > var_max){
            dim = d;
            mean_dim = curr_mean;
            var_max = curr_var;
        }
    }

    TSVQNode* node = malloc(sizeof(TSVQNode));
    if(!node){return NULL;}
    if (var_max < VAR_TH){
        node->dimension = idc[0];
        node->centroid = centre;
        node->lower = NULL;
        node->higher = NULL;
    }
    else{
        node->dimension = dim;
        node->centroid = centre;

        int lower_cnt = 0;
        for (int i = 0; i < num_idc; i++){
            int idx = idc[i];
            if (nbhs[idx * nbhSize + dim] < mean_dim){lower_cnt++;}
        }

        int* lower_idc = malloc(lower_cnt * sizeof(int));
        int* higher_idc = malloc((num_idc - lower_cnt) * sizeof(int));
        int lower_c = 0;
        int higher_c = 0;
        for (int i = 0; i < num_idc; i++){
            int idx = idc[i];
            if (nbhs[idx * nbhSize + dim] < mean_dim){
                lower_idc[lower_c] = idx;
                lower_c++;
            }
            else{
                higher_idc[higher_c] = idx;
                higher_c++;
            }
        }

        node->lower = buildTSVQTree(nbhs, lower_idc, lower_cnt, nbhSize, node);
        node->higher = buildTSVQTree(nbhs, higher_idc, (num_idc - lower_cnt), nbhSize, node);
        
        free(lower_idc);
        free(higher_idc);
    }

    return node;
}

double mean(byte* nbhs, int* idc, int num_idc, int dim, int nbhSize){
    double sum = 0;
    for (int i = 0; i < num_idc; i++){
        int idx = idc[i];
        sum += nbhs[idx * nbhSize + dim];
    }
    sum /= num_idc;
    return sum;
}

double var(byte* nbhs, int* idc, int num_idc, int dim, int nbhSize, double mean){
    double sum = 0;
    for (int i = 0; i < num_idc; i++){
        int idx = idc[i];
        sum += pow(((double) nbhs[idx * nbhSize + dim]) - mean, 2.0);
    }
    sum /= num_idc;
    return sum;
}

void freeTSVQ(TSVQNode* node){
    if (node == NULL) {
        return;
    }
    freeTSVQ(node->lower);
    freeTSVQ(node->higher);
    free(node->centroid);
    free(node);
}

void freeBaum(TSVQNode** tree){
    for (int i = 0; i < LEVELS; i++){
        freeTSVQ(tree[i]);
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

void savePyramidImageLevel(byte* g, int img_size, int l, char* s) {
    byte* pnt = &g[l * img_size * img_size * CHANNELS];
    int lvl_size = img_size >> l;
    char filename[50];
    snprintf(filename, sizeof(filename), "output/%s_pyramid_level_%d.png", s, l);
    stbi_write_png(filename, lvl_size, lvl_size, CHANNELS, pnt, lvl_size * CHANNELS);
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