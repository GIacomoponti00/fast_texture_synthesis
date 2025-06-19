// Calculate iOPS, FLOPS, ConversionsOPs for all v6 versions.

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <immintrin.h>
// I think this define needs to be specified 
// otherwise we get linker errors
#define STB_IMAGE_IMPLEMENTATION
#include "../include/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../include/stb_image_write.h"

#include "../src/benchmark/tsc_x86.h"
float f = 2.4; 
#define RUNTIME(name, block) do { \
    myInt64 _start = start_tsc(); \
    block \
    myInt64 _end = stop_tsc(_start); \
    printf("PROFILE [%s]: %lld cycles (%.6f s)\n", name, _end, _end / (f * 1e9)); \
} while (0)


//# define DEBUG
#define MAIN

// tuple/pair struct 
typedef struct { 
    int x; 
    int y; 

} Pair; 


#define ANALYSIS //ENABLE THIS TO COUNT OPERATIONS

long count_iOPs= 0;
long count_flOPs= 0;
long count_conversions = 0; //#conversions uint8_t->float


//----------------constants---------------------//
const int neighborhood_size = 9; 
const int upper_neighborhood_size = 3;

#define NUM_LEVELS 5 

//HARDCODED NEIGHBORHOODS COORDINATES
#define NEIGHBORHOOD_PAIRS 40
static const Pair NEIGHBORHOOD_COORDS[NEIGHBORHOOD_PAIRS] = { 
    {-4, -4}, {-4, -3}, {-4, -2}, {-4, -1}, {-4,  0}, {-4,  1}, {-4,  2}, {-4,  3}, {-4,  4},
    {-3, -4}, {-3, -3}, {-3, -2}, {-3, -1}, {-3,  0}, {-3,  1}, {-3,  2}, {-3,  3}, {-3,  4},
    {-2, -4}, {-2, -3}, {-2, -2}, {-2, -1}, {-2,  0}, {-2,  1}, {-2,  2}, {-2,  3}, {-2,  4},
    {-1, -4}, {-1, -3}, {-1, -2}, {-1, -1}, {-1,  0}, {-1,  1}, {-1,  2}, {-1,  3}, {-1,  4},
    { 0, -4}, { 0, -3}, { 0, -2}, { 0, -1}
};

#define UPPER_NEIGHBORHOOD_PAIRS 9
static const Pair UPPER_NEIGHBORHOOD_COORDS[UPPER_NEIGHBORHOOD_PAIRS] = {
    {-1, -1}, {-1,  0}, {-1,  1},
    { 0, -1}, { 0,  0}, { 0,  1},
    { 1, -1}, { 1,  0}, { 1,  1}
};


//helpers for gaussia pyramid, doing it inplace for now
void gaussian_blur(uint8_t *input, int width, int height, uint8_t *output, float kernel[5][5])
{

    //iterate over all pixels of the image
    for (int x = 0; x < width; x++)
    { 
        for(int y = 0; y < height; y++)
        {

            float sum[3] = {0,0,0}; //process 3 channels

            //kernel contribution to the pixel
            for (int ky = -2; ky <= 2; ky++) {
                for (int kx = -2; kx <= 2; kx++) {
                    //the correct idea should be to wrap around since we are generating the same texture
                    // but maybe can also be done with zero padding
                    int iy = (y + ky + height) % height; 
                    int ix = (x + kx + width) % width;
                    for (int u=0; u < 3; u++){
                        sum[u] += input[3*(iy * width + ix)+u] * kernel[ky + 2][kx + 2];
                    }
                }
            }

            

            for(int u=0; u < 3; u++){
                if (sum[u] < 0.0f) sum[u] = 0.0f; //clip 
                if (sum[u] > 255.0f) sum[u] = 255.0f; //clip 
                output[3*(y * width + x) + u] = (uint8_t)(sum[u]);
            }
        }
    }

}

// downsample by 2
void downsample(uint8_t *input, int output_width, int output_height, uint8_t *output)
{
    for(int x = 0; x < output_width; x++)
    {
        for(int y = 0; y < output_height; y++)
        {
            // take every 2 pixels
            for(int u=0; u < 3; u++){
                output[3*(y *(output_width) + x)+ u] = input[3*((2 * y* 2 * output_width) + (2*x))+u]; 
            }

        }
    }
}

// TODO: build the gaussian pyramid, pyramid should be a list of images
uint8_t **gaussian_pyramid(uint8_t *image, int levels, int width, int height, float kernel[5][5])
{ 

    int image_size = width * height; 

    //pyramid is set as pointer to pointer to image
    uint8_t **pyramid = (uint8_t **)malloc(levels * sizeof(uint8_t *)); 

    //first level is input image
    pyramid[0] = (uint8_t *) malloc(image_size * 3); 

    for (int i = 0; i < image_size*3; i++)
    {
        pyramid[0][i] = image[i]; 

    }


    //for every level we need to blur and downsample
    for (int i = 1; i < levels; i++)
    {

        uint8_t *blurred_image = (uint8_t *)malloc(image_size * 3);
        gaussian_blur(pyramid[i-1], width, height, blurred_image, kernel); 

        width /= 2; 
        height /= 2; 

        image_size = width * height; 

        uint8_t *downsampled_image = (uint8_t *)malloc(image_size * 3); 

        downsample(blurred_image, width, height, downsampled_image);

        pyramid[i] = (uint8_t *) malloc(image_size * 3); 

        //assign matrix
        for (int j = 0; j < image_size*3; j++)
        {   
            pyramid[i][j] = downsampled_image[j]; 

        }

        free(blurred_image);
        free(downsampled_image);

    }


    return pyramid;
}

//sum of squared differences, loop unrolled
float match_neighborhood(uint8_t *Na, uint8_t *Ns, int n_size){
    float t01,t23,t45,t67,t03,t47,t55;
    float temp[8];
    float sum = 0.0f;
    int i=0; 
    __m256 acc = _mm256_setzero_ps();
    __m256 acc0 = _mm256_setzero_ps();
    __m256 acc1 = _mm256_setzero_ps();
    __m256 acc2 = _mm256_setzero_ps();
    __m256 acc3 = _mm256_setzero_ps();
    __m256 acc4 = _mm256_setzero_ps();
    __m256 acc5 = _mm256_setzero_ps();
    __m256 acc6 = _mm256_setzero_ps();
    __m256 acc7 = _mm256_setzero_ps();
    __m256 acc8 = _mm256_setzero_ps();
    for (i; i < n_size*3 -64; i += 64) {
        #ifdef ANALYSIS 
            count_flOPs+=192;
            count_conversions+=128;
        #endif

        __m256 a0 = _mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(_mm_loadl_epi64((__m128i const*)&Na[i])));
        __m256 b0 = _mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(_mm_loadl_epi64((__m128i const*)&Ns[i])));
        __m256 a1 = _mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(_mm_loadl_epi64((__m128i const*)&Na[i + 8])));
        __m256 b1 = _mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(_mm_loadl_epi64((__m128i const*)&Ns[i + 8])));

        __m256 a2 = _mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(_mm_loadl_epi64((__m128i const*)&Na[i + 16])));
        __m256 b2 = _mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(_mm_loadl_epi64((__m128i const*)&Ns[i + 16])));
        __m256 a3 = _mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(_mm_loadl_epi64((__m128i const*)&Na[i + 24])));
        __m256 b3 = _mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(_mm_loadl_epi64((__m128i const*)&Ns[i + 24])));

        __m256 a4 = _mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(_mm_loadl_epi64((__m128i const*)&Na[i + 32])));
        __m256 b4 = _mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(_mm_loadl_epi64((__m128i const*)&Ns[i + 32])));
        __m256 a5 = _mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(_mm_loadl_epi64((__m128i const*)&Na[i + 40])));
        __m256 b5 = _mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(_mm_loadl_epi64((__m128i const*)&Ns[i + 40])));

        __m256 a6 = _mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(_mm_loadl_epi64((__m128i const*)&Na[i + 48])));
        __m256 b6 = _mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(_mm_loadl_epi64((__m128i const*)&Ns[i + 48])));
        __m256 a7 = _mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(_mm_loadl_epi64((__m128i const*)&Na[i + 56])));
        __m256 b7 = _mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(_mm_loadl_epi64((__m128i const*)&Ns[i + 56])));

        __m256 d0 = _mm256_sub_ps(a0, b0);
        __m256 d1 = _mm256_sub_ps(a1, b1);
        __m256 d2 = _mm256_sub_ps(a2, b2);
        __m256 d3 = _mm256_sub_ps(a3, b3);
        __m256 d4 = _mm256_sub_ps(a4, b4);
        __m256 d5 = _mm256_sub_ps(a5, b5);
        __m256 d6 = _mm256_sub_ps(a6, b6);
        __m256 d7 = _mm256_sub_ps(a7, b7);

        __m256 mul0 = _mm256_mul_ps(d0,d0);
        __m256 mul2 = _mm256_mul_ps(d2,d2);
        __m256 mul4 = _mm256_mul_ps(d4,d4);
        __m256 mul6 = _mm256_mul_ps(d6,d6);

        acc1 = _mm256_fmadd_ps(d1, d1, mul0);
        acc3 = _mm256_fmadd_ps(d3, d3, mul2);
        acc5 = _mm256_fmadd_ps(d5, d5, mul4);
        acc7 = _mm256_fmadd_ps(d7, d7, mul6);

        acc2 = _mm256_add_ps(acc3, acc1);
        acc6 = _mm256_add_ps(acc5, acc7);
        acc8 = _mm256_add_ps(acc2, acc6);
        acc = _mm256_add_ps(acc, acc8);
        }
        _mm256_storeu_ps(temp, acc);

    for (; i < n_size*3; i++){
        float diff = (float)Na[i] - (float)Ns[i]; 
        sum += (diff *diff);
        #ifdef ANALYSIS
            count_flOPs+=3;
            count_conversions+=2;
        #endif
    }
    
    
    _mm256_storeu_ps(temp, acc);
    t01 = temp[0] + temp[1];
    t23 = temp[2] + temp[3];
    t45 = temp[4] + temp[5];
    t67 = temp[6] + temp[7];
    t03 = t01+t23;
    t47 = t45+t67;
    t55 = t03 + t47;
    #ifdef ANALYSIS 
        count_flOPs+=8;
    #endif
    sum += t55;
    


    return sum;
}

// no modulo optimization
void build_neighborhood(uint8_t *N, uint8_t **G, int *level_dim, int level, int x, int y)
{
 
    int w = level_dim[level]; 
    uint8_t *level_data = G[level];
    #ifdef ANALYSIS
        count_iOPs+=2; 
    #endif
    int w1 = w-1; // compute w-1 before the loop

    for (int k=0; k < NEIGHBORHOOD_PAIRS; k++){
        #ifdef ANALYSIS
            count_iOPs+=6; 
        #endif
        int i = NEIGHBORHOOD_COORDS[k].x;
        int j = NEIGHBORHOOD_COORDS[k].y;
        

        //works if we ensure w is power of 2 
        int yy = (y + j) & w1; 
        int xx = (x + i) & w1; 

        int base_idx = 3 * (xx * w + yy); 
        int idx2 = 3*k; 
        
        N[idx2] = level_data[base_idx];
        N[idx2+1] = level_data[base_idx+1];
        N[idx2+2] = level_data[base_idx+2];
        
    }
 
    //fill from upper neighborhood
    if (level < 4){
        int wu = level_dim[level+1];
        //int hu = level_dim[level+1];
        uint8_t *upper_level = G[level+1];
        #ifdef ANALYSIS
            count_iOPs+=1; 
        #endif
        int wu1 = wu-1; // compute ww-1 before the loop


        for (int n = 0; n<9; n++){
            #ifdef ANALYSIS
                count_iOPs+=7; 
            #endif
            int i = UPPER_NEIGHBORHOOD_COORDS[n].x;
            int j = UPPER_NEIGHBORHOOD_COORDS[n].y;

            //shift instead of division
            int x2 = x >> 1; 
            int y2 = y >> 1; 
            

            int yy = (y2 + j) & wu1;
            
            int xx = (x2 + i) & wu1;

            int base_idx = 3 * (xx * wu + yy);
            int neigh_idx = 3 * (n+NEIGHBORHOOD_PAIRS); 
            N[neigh_idx] = upper_level[base_idx];
            N[neigh_idx+1] = upper_level[base_idx+1];
            N[neigh_idx+2] = upper_level[base_idx+2];
            
        }
    }
}


Pair find_best_match(uint8_t *Ns, uint8_t *Na, uint8_t **Ga, uint8_t **Gs, int level, int xs, int ys, 
                        int* level_dim_a, int *level_dim_s)                         
{

    Pair best_pixel = {-1, -1};
    float C = INFINITY;

    // get target neighborhood
    build_neighborhood(Ns, Gs, level_dim_s, level, xs, ys);

    const int total_size = NEIGHBORHOOD_PAIRS + (level < 4 ? 9 : 0);
    #ifdef ANALYSIS
        count_iOPs+=2; 
    #endif
    
    int size = level_dim_a[level];

    //better cache locality (doesnt really change anything)
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {

            //get candidate neighborhood
            build_neighborhood(Na, Ga, level_dim_a, level, x, y);

            //compare neighborhoods
            float C_new = match_neighborhood(Na, Ns, total_size);
            #ifdef ANALYSIS
                count_flOPs+=1; 
            #endif
            //update best match
            if (C_new < C) {
                C = C_new;
                best_pixel.x = x;
                best_pixel.y = y;
            }
        }
    }
    return best_pixel;
}



void create_pyramid_shapes(int levels[], int start_size)
{ 
    for (int lvl = 0; lvl < NUM_LEVELS; lvl++)
    {
        levels[lvl] = start_size; 
        start_size /= 2; 
    } 

}


uint8_t * synthesize_texture(const char *input_path, int output_size)
{ 

    //constant kernel for now, 
    // set it up here beacuse we will need to adjust the kernel depending on the size
    // generate_kernel(kernel_size){}
    float kernel[5][5] = { 
        {1/256.0f,  4/256.0f,  6/256.0f,  4/256.0f, 1/256.0f},
        {4/256.0f, 16/256.0f, 24/256.0f, 16/256.0f, 4/256.0f},
        {6/256.0f, 24/256.0f, 36/256.0f, 24/256.0f, 6/256.0f},
        {4/256.0f, 16/256.0f, 24/256.0f, 16/256.0f, 4/256.0f},
        {1/256.0f,  4/256.0f,  6/256.0f,  4/256.0f, 1/256.0f}
    }; 

    //initialize the new Image as random noise
    uint8_t *Is = (uint8_t *) malloc(output_size * output_size * 3); 
    //initialize the image as random noise
    for (int i = 0; i < output_size * output_size * 3; i++) {
        Is[i] = rand() % 256;
    }
    
    int width, height, channels;
    // the last arg determines the channel number, 
    // this should be enough to downsample
    // Ia needs to be divisible by 2 * levels
    uint8_t *Ia = stbi_load(input_path, &width, &height, &channels, 3); 

    
    uint8_t **Ga = gaussian_pyramid(Ia, 5, width, height, kernel);

    uint8_t **Gs = gaussian_pyramid(Is, 5, output_size, output_size, kernel); 
   
    int level_dim_a[NUM_LEVELS]; 
    create_pyramid_shapes(level_dim_a, width); 

    int level_dim_s[NUM_LEVELS]; 
    create_pyramid_shapes(level_dim_s, output_size);
    
    for(int level = 4; level >= 0; level--)
    { 
        //reuse buffers
        int tot_size = NEIGHBORHOOD_PAIRS + (level < 4 ? 9 : 0);
        uint8_t *Ns = malloc(tot_size *3);
        uint8_t *Na = malloc(tot_size *3);

        int dim_s = level_dim_s[level]; 

        uint8_t *Gs_lvl = Gs[level]; 
        uint8_t *Ga_lvl = Ga[level]; 


        for (int x = 0; x < dim_s; x++) {
            for (int y = 0; y < dim_s; y++) {
                Pair best = find_best_match(
                    Ns, Na, Ga, Gs, level, x, y,
                    level_dim_a, level_dim_s
                );

                int idx1 = 3*(x*dim_s + y); 
                int idx2 = 3*(best.x * level_dim_a[level] + best.y); 


                Gs_lvl[idx1++] = Ga_lvl[idx2++]; 
                Gs_lvl[idx1++] = Ga_lvl[idx2++]; 
                Gs_lvl[idx1] = Ga_lvl[idx2]; 
                
            }
        } 
        
        free(Na); 
        free(Ns);
    }

    return Gs[0]; 
}


// #ifdef MAIN
//input image
int main(int argc, char* argv[]){

    if (argc < 3) {
        printf("Usage: %s <image_path> <output_size> \n", argv[0]);
        return 1;
    }

    const char* image_path = argv[1];
    printf("Image path: %s\n", image_path);

    int output_size = atoi(argv[2]); 
    printf("Output size: %d \n", output_size);

    uint8_t *synthesized; 

    RUNTIME("Synthesize texture", 
        { synthesized = synthesize_texture(image_path, output_size); } 
    );
    
    printf("Number of iOPs = %lu\nNumber of flOPs = %lu\nNumber of conversions: %lu\nTOTAL COST = %lu\n\n", count_iOPs,count_flOPs,count_conversions, count_iOPs+count_flOPs+count_conversions);
    stbi_write_jpg("../src/output/synthesized_v6.jpg", output_size, output_size, 3, synthesized, 100);
    return 0;
}
// #endif