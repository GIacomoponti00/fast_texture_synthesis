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

typedef struct TreeNode {
    byte* vector;
    int x, y;
    struct TreeNode* left;
    struct TreeNode* right;
} TreeNode;

#define INPUT_SIZE 64
#define CHANNELS 3
#define LEVELS 4
#define NBH 13

byte* initailize(int outputSize);
byte* buildPyramid(byte* i, int img_size);
byte* findBestMatch(byte* ga, byte* gs, int l, int xs, int ys, int size_l, int levelSize);
byte* buildNeighbourhood(byte* g, int l, int x, int y, int size_l, int levelSize);
int match(byte* na, byte* ns, int l);
void reconPyramide(byte* is, byte* gs, int outputSize);
void savePyramidImageLevel(byte* g, int img_size, int l);
void saveTexture(byte* i, int img_size, const char* s);
int wrap(int idx, int size);
TreeNode* buildTSVQ(byte* ga, int l, int size_l, int levelSize, int depth);
TreeNode* searchTSVQ(TreeNode* node, byte* ns, int l);


// Synthese

byte* textureSynthesis(byte* ia, int outputSize){
    byte* is = initailize(outputSize);
    byte* ga = buildPyramid(ia, INPUT_SIZE);
    byte* gs = buildPyramid(is, outputSize);
    int levelSize_gs = outputSize * outputSize * CHANNELS;

    // Phase 1
    for (int l = LEVELS - 1; l >= 0; l--){
        printf("Level %d\n", l);
        int size_l = outputSize >> l;
        byte* g = &gs[l * levelSize_gs];
        for (int xs = 0; xs < size_l; xs++){
            for (int ys = 0; ys < size_l; ys++){
                byte* c = findBestMatch(ga, gs, l, xs, ys, size_l, levelSize_gs);
                int pixel = l * levelSize_gs + xs * size_l * CHANNELS + ys * CHANNELS;
                g[(xs * size_l + ys) * CHANNELS + 0] = c[0];
                g[(xs * size_l + ys) * CHANNELS + 1] = c[1];
                g[(xs * size_l + ys) * CHANNELS + 2] = c[2];
                free(c);
            }
        }
    }
    reconPyramide(is, gs, outputSize);
    saveTexture(is, outputSize, "phase1");
    free(gs);
    free(ga);
    return is;
}


byte* initailize(int outputSize){
    byte* is = malloc(outputSize * outputSize * CHANNELS);
    if (!is) {
        fprintf(stderr, "Speicherzuweisung fehlgeschlagen (initailize)\n");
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
byte* findBestMatchExhaustive(byte* ga, byte* gs, int l, int xs, int ys, int size_l, int levelSize){
    int nbh = NBH - 2 * l;
    byte* ns = buildNeighbourhood(gs, l, xs, ys, size_l, levelSize);
    byte* na_best = buildNeighbourhood(ga, l, 0, 0, size_l, levelSize);
    byte* pnt = &ga[l * levelSize];
    byte* c = malloc(3);
    if(!c){ return NULL; }
    c[0] = pnt[0]; c[1] = pnt[1]; c[2] = pnt[2];
    int dst = match(na_best, ns, l);

    for (int xa = 0; xa < size_l; xa++){
        for (int ya = 0; ya < size_l; ya++){
            byte* na = buildNeighbourhood(ga, l, xa, ya, size_l, levelSize);
            int newDst = match(na, ns, l);
            if (newDst < dst){
                dst = newDst;
                int idx = xa * size_l * CHANNELS + ya * CHANNELS;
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

byte* findBestMatch(byte* ga, byte* gs, int l, int xs, int ys, int size_l, int levelSize){
    byte* ns = buildNeighbourhood(gs, l, xs, ys, size_l, levelSize);

    static TreeNode* tree = NULL;
    if (!tree) {
        printf("TSVQ-Baum aufbauen für Level %d...\n", l);
        tree = buildTSVQ(ga, l, size_l, levelSize, 4); // Tiefe 4 z. B.
    }

    TreeNode* best = searchTSVQ(tree, ns, l);
    byte* c = malloc(3);
    byte* pnt = &ga[l * levelSize];
    int idx = best->x * size_l * CHANNELS + best->y * CHANNELS;
    c[0] = pnt[idx];
    c[1] = pnt[idx + 1];
    c[2] = pnt[idx + 2];
    free(ns);
    return c;
}

byte* buildNeighbourhood(byte* g, int l, int x, int y, int size_l, int levelSize){
    int nbh = NBH - 2 * l;
    int offset = nbh / 2;
    byte* pnt = &g[l * levelSize];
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
            int xg = wrap(x + i, size_l);
            int yg = wrap(y + j, size_l);
            
            for (int c = 0; c < CHANNELS; c++){
                n[cnt] = pnt[xg * size_l * CHANNELS + yg * CHANNELS + c];
                cnt++;
            }
        }
    }
    if (l < LEVELS - 1){
        int nbhn = nbh - 2;
        int offsetn = nbhn / 2;   
        byte* pntn = &g[(l + 1) * levelSize];
        for (int i = -offsetn; i <= offsetn; i++){
            for (int j = -offsetn; j <= offsetn; j++){
                int xg = wrap(x/2 + i, size_l/2);
                int yg = wrap(y/2 + j, size_l/2);
                
                for (int c = 0; c < CHANNELS; c++){
                    n[cnt] = pntn[xg * size_l/2 * CHANNELS + yg * CHANNELS + c];
                    cnt++;
                }
            }
        }
    }
    return n;
}

int match(byte* na, byte* ns, int l){
    int nbh = NBH - 2 * l;
    int len = 0;
    int current_fields = nbh * nbh / 2 + 1;
    if (l < LEVELS - 1){
        len = (current_fields + ((nbh - 2) * (nbh - 2))) * CHANNELS;
    }
    else{
        len = current_fields * CHANNELS;
    }
    int dist = 0;
    for (int i = 0; i < len; i++){
        int dif = na[i] - ns[i];
        dist += dif * dif;
    }
    return dist;
}

void reconPyramide(byte* is, byte* gs, int outputSize){
    memcpy(is, gs, outputSize * outputSize * CHANNELS);
}

TreeNode* buildTSVQ(byte* ga, int l, int size_l, int levelSize, int depth) {
    int total = size_l * size_l;
    if (total == 0 || depth <= 0) return NULL;

    // Vektoren extrahieren
    byte** vectors = malloc(total * sizeof(byte*));
    int* xs = malloc(total * sizeof(int));
    int* ys = malloc(total * sizeof(int));

    for (int i = 0; i < size_l; i++) {
        for (int j = 0; j < size_l; j++) {
            int idx = i * size_l + j;
            vectors[idx] = buildNeighbourhood(ga, l, i, j, size_l, levelSize);
            xs[idx] = i;
            ys[idx] = j;
        }
    }

    // Mittelwert bestimmen
    int len = match(vectors[0], vectors[0], l); // nutzt Länge zur Berechnung
    byte* mean = calloc(len, sizeof(byte));
    for (int i = 0; i < total; i++) {
        for (int j = 0; j < len; j++) {
            mean[j] += vectors[i][j] / total;
        }
    }

    // In zwei Gruppen clustern
    int mid = total / 2;
    TreeNode* node = malloc(sizeof(TreeNode));
    node->vector = mean;
    node->x = xs[0];
    node->y = ys[0];

    // Rekursiv links und rechts bauen (hier: simple Zweiteilung)
    // Besser: K-means oder PCA-Projektion verwenden
    node->left = buildTSVQ(ga, l, size_l / 2, levelSize, depth - 1);
    node->right = buildTSVQ(ga, l, size_l / 2, levelSize, depth - 1);

    for (int i = 0; i < total; i++) free(vectors[i]);
    free(vectors);
    free(xs);
    free(ys);

    return node;
}

TreeNode* searchTSVQ(TreeNode* node, byte* ns, int l) {
    if (!node || (!node->left && !node->right)) return node;

    int d_left = node->left ? match(node->left->vector, ns, l) : INT_MAX;
    int d_right = node->right ? match(node->right->vector, ns, l) : INT_MAX;

    if (d_left < d_right) return searchTSVQ(node->left, ns, l);
    else return searchTSVQ(node->right, ns, l);
}



// C-Hauptteil

int load_full_image_rgba(const char *filename, byte* image) {
    int w, h, channels;
    unsigned char *data = stbi_load(filename, &w, &h, &channels, CHANNELS);

    if (!data) {
        fprintf(stderr, "Fehler beim Laden: %s\n", filename);
        return 0;
    }

    if (w != INPUT_SIZE || h != INPUT_SIZE) {
        fprintf(stderr, "Falsche Bildgröße (%dx%d statt %dx%d)\n", w, h, INPUT_SIZE, INPUT_SIZE);
        stbi_image_free(data);
        return 0;
    }

    memcpy(image, data, INPUT_SIZE * INPUT_SIZE * CHANNELS);
    stbi_image_free(data);
    return 1;
}

void savePyramidImageLevel(byte* g, int img_size, int l) {
    byte* pnt = &g[l * img_size * img_size * CHANNELS];
    int lvl_size = img_size / (1 << l);
    char filename[50];
    snprintf(filename, sizeof(filename), "output/pyramid_level_%d.png", l);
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

    byte* ia = malloc(INPUT_SIZE * INPUT_SIZE * CHANNELS);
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