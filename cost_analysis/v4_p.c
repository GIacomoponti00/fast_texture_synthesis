// OPTIMIZATION: OPTIMIZED SYNTHESIZE TEXTURE (common subexpressions and loop unrolling for channels)
//               + REMOVED SIZEOF(uint8_t) = 1

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>

#define STB_IMAGE_IMPLEMENTATION
#include "../include/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../include/stb_image_write.h"
//MACRO FOR RUNTIME MEASUREMENTS
#include "../src/benchmark/tsc_x86.h"

float f = 2.4; 
#define RUNTIME(name, block) do { \
    myInt64 _start = start_tsc(); \
    block \
    myInt64 _end = stop_tsc(_start); \
    printf("PROFILE [%s]: %lld cycles (%.6f s)\n", name, _end, _end / (f * 1e9)); \
} while (0)


// tuple/pair struct 
typedef struct { 
    int x; 
    int y; 

} Pair; 


#define ANALYSIS //ENABLE THIS TO COUNT OPERATIONS

long count_iOPs= 0;
long count_flOPs =0;
long count_conversions=0;


//----------------constants---------------------//
const int neighborhood_size = 9; 
const int upper_neighborhood_size = 3;

//OPTIMIZATION: HARDCODED NEIGHBORHOODS COORDINATES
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

#define NUM_LEVELS 5 

//----------------constants---------------------//

void create_pyramid_shapes(int levels[], int start_size)
{ 
    for (int lvl = 0; lvl < NUM_LEVELS; lvl++)
    {
        levels[lvl] = start_size; 
        start_size /= 2; 
        #ifdef ANALYSIS
            count_iOPs+=3; // 1 comparison, 1 add, 1 div
        #endif

    } 

}


//helpers for gaussia pyramid, doing it inplace for now
void gaussian_blur(uint8_t *input, int width, int height, uint8_t *output, float kernel[5][5])
{

    //iterate over all pixels of the image
    for (int x = 0; x < width; x++)
    { 
        #ifdef ANALYSIS
            count_iOPs+=2;
        #endif

        for(int y = 0; y < height; y++)
        {
            #ifdef ANALYSIS
                count_iOPs+=3; // counting ky = -2 too
            #endif

            float sum[3] = {0,0,0}; //process 3 channels
            //kernel contribution to the pixel
            for (int ky = -2; ky <= 2; ky++) {
                #ifdef ANALYSIS
                    count_iOPs+=3;
                #endif
                for (int kx = -2; kx <= 2; kx++) {
                    //the correct idea should be to wrap around since we are generating the same texture
                    // but maybe can also be done with zero padding
                    int iy = (y + ky + height) % height; 
                    int ix = (x + kx + width) % width;
                    #ifdef ANALYSIS
                        count_iOPs+=8;
                    #endif
                    for (int u=0;u<3;u++){
                        sum[u] += input[3*(iy * width + ix)+u] * kernel[ky + 2][kx + 2];
                        #ifdef ANALYSIS
                            count_iOPs+=4;
                        #endif
                    }
                }
            }

            

            for(int u=0;u<3;u++){
                if (sum[u] < 0.0f) sum[u] = 0.0f;//clip 
                if (sum[u] > 255.0f) sum[u] = 255.0f;//clip 
                output[3*(y * width + x) + u] = (uint8_t)(sum[u]);
                #ifdef ANALYSIS
                    count_flOPs+=2;
                    count_iOPs+=2;
                #endif
            }
        }
    }

}

// downsample by 2
void downsample(uint8_t *input, int output_width, int output_height, uint8_t *output)
{
    for(int x = 0; x < output_width; x++)
    {
        #ifdef ANALYSIS
            count_iOPs+=2;
        #endif
        for(int y = 0; y < output_height; y++)
        {
            #ifdef ANALYSIS
                count_iOPs+=2;
            #endif
            // take every 2 pixels
            for(int u=0;u<3;u++){
                output[3*(y *(output_width) + x)+ u] = input[3*((2 * y* 2 * output_width) + (2*x))+u]; 
                #ifdef ANALYSIS
                    count_iOPs+=2;
                #endif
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
    #ifdef ANALYSIS
        count_iOPs+=3;
    #endif
    #ifdef ANALYSIS
        count_iOPs+=1; //image_size*3
    #endif
    for (int i = 0; i < image_size*3; i++)
    {
        #ifdef ANALYSIS
            count_iOPs+=2; //1 comparison , 1 add every iteration
        #endif
        pyramid[0][i] = image[i]; 

    }


    //for every level we need to blur and downsample
    for (int i = 1; i < levels; i++)
    {

        uint8_t *blurred_image = (uint8_t *)malloc(image_size *3);
        gaussian_blur(pyramid[i-1], width, height, blurred_image, kernel); 

        width /= 2; 
        height /= 2; 

        image_size = width * height; 

        uint8_t *downsampled_image = (uint8_t *)malloc(image_size *3); 

        downsample(blurred_image, width, height, downsampled_image);

        pyramid[i] = (uint8_t *) malloc(image_size *3);
        #ifdef ANALYSIS
            count_iOPs+=9; 
        #endif 

        //assign matrix
        for (int j = 0; j < image_size*3; j++)
        {
            pyramid[i][j] = downsampled_image[j]; 
            #ifdef ANALYSIS
                count_iOPs+=2; 
            #endif

        }

        free(blurred_image);
        free(downsampled_image);

    }


    return pyramid;
}



//sum of squared differences: OPTIMIZED -> LOOP UNROLLING
float match_neighborhood(uint8_t *Na, uint8_t *Ns, int n_size){
    float sum = 0.0f;
    int i; 
    #ifdef ANALYSIS
        count_iOPs+=2; // n_size * 3 - 4
    #endif
    for (i = 0; i < n_size * 3 - 4; i+=4){
        #ifdef ANALYSIS
            count_iOPs+=2; // comparison and i+=4 
            count_flOPs+=12;
            count_conversions+=8;
        #endif
        float diff1 = (float)Na[i] - (float)Ns[i];
        float diff2 = (float)Na[i+1] - (float)Ns[i+1];
        float diff3 = (float)Na[i+2] - (float)Ns[i+2];
        float diff4 = (float)Na[i+3] - (float)Ns[i+3];

        sum += (diff1*diff1) + (diff2*diff2) + (diff3*diff3) + (diff4*diff4);
    }
    #ifdef ANALYSIS
        count_iOPs+=1; // n_size * 3 
    #endif

    for (; i < n_size*3; i++){
        float diff = (float)Na[i] - (float)Ns[i]; 
        sum += (diff *diff);
        #ifdef ANALYSIS
            count_iOPs+=2; 
            count_flOPs+=3;
            count_conversions+=2;
        #endif
    }

    return sum;
}



// build neighborhood: OPTIMIZED -> COMMON SUBEXRESSION, NO MODULO and LOOP UNROLLING for each channel
uint8_t *build_neighborhood(uint8_t **G, int *level_dim, int level, int x, int y, 
                            int neighborhood_size, int upper_neighborhood_size)
{

    int tot_size = NEIGHBORHOOD_PAIRS + (level < 4 ? 9 : 0);
    uint8_t *pixels = malloc(tot_size * 3);
 
    int w = level_dim[level]; 
    uint8_t *level_data = G[level];
    #ifdef ANALYSIS
        count_iOPs+=4; 
    #endif

    for (int k=0; k < NEIGHBORHOOD_PAIRS; k++){
        int i = NEIGHBORHOOD_COORDS[k].x;
        int j = NEIGHBORHOOD_COORDS[k].y;

        //works if we ensure w is power of 2!! 
        int yy = (y + j) & (w - 1); 
        int xx = (x + i) & (w - 1); 

        int base_idx = 3 * (xx * w + yy); 
        int idx2 = 3 * k; 
        #ifdef ANALYSIS
            count_iOPs+=11; 
        #endif

        pixels[idx2++] = level_data[base_idx++];
        pixels[idx2++] = level_data[base_idx++];
        pixels[idx2] = level_data[base_idx];
    }
 
    //fill from upper neighborhood
    if (level < 4){
        int wu = level_dim[level+1];
        //int hu = level_dim[level+1];
        uint8_t *upper_level = G[level+1];

        for (int n = 0; n<9; n++){
            #ifdef ANALYSIS
                count_iOPs+=11; 
            #endif
            int i = UPPER_NEIGHBORHOOD_COORDS[n].x;
            int j = UPPER_NEIGHBORHOOD_COORDS[n].y;

            //shift instead of division
            int x2 = x >> 1; 
            int y2 = y >> 1; 

            int yy = (y2 + j) & (wu - 1);
            int xx = (x2 + i) & (wu - 1);

            int base_idx = 3 * (xx * wu + yy);
            int neigh_idx = 3 * (n+NEIGHBORHOOD_PAIRS); 

            pixels[neigh_idx++] = upper_level[base_idx++];
            pixels[neigh_idx++] = upper_level[base_idx++];
            pixels[neigh_idx] = upper_level[base_idx];
        }
    }

    return pixels;
 
 }


Pair find_best_match(uint8_t **Ga, uint8_t **Gs, int level, int xs, int ys, 
                        int* level_dim_a, int *level_dim_s,
                        int neighborhood_size, int upper_neighborhood_size)                         
{

    Pair best_pixel = {-1, -1};
    float C = INFINITY;

    // get target neighborhood
    uint8_t *Ns = build_neighborhood(Gs, level_dim_s, level, xs, ys,
                                    neighborhood_size, upper_neighborhood_size);
    

    const int total_size = NEIGHBORHOOD_PAIRS + (level < 4 ? 9 : 0);
    #ifdef ANALYSIS
        count_iOPs+=3; 
    #endif

    for (int x = 0; x < level_dim_a[level]; x++) {
        #ifdef ANALYSIS
            count_iOPs+=2; 
        #endif
        for (int y = 0; y < level_dim_a[level]; y++) {
        #ifdef ANALYSIS
            count_iOPs+=2; 
        #endif
        //get candidate neighborhood
        uint8_t *Na = build_neighborhood(Ga, level_dim_a, level, x, y,
                                neighborhood_size, upper_neighborhood_size);

        //compare neighborhoods
        float C_new = match_neighborhood(Na, Ns, total_size);

        //update best match
        if (C_new < C) {
            #ifdef ANALYSIS
                count_flOPs+=1; 
            #endif
            C = C_new;
            best_pixel.x = x;
            best_pixel.y = y;
        }

        free(Na);
        }
    }

    free(Ns);
    return best_pixel;
}


// OPTIMIZED -> COMMON SUBEXPRESSION and LOOP UNROLLING FOR EACH CHANNEL    
uint8_t * synthesize_texture(const char *input_path, int output_size)
{ 

    //constant kernel for now, 
    // set it up here beacuse we will need to adjust the kernel depending on the size
    // generate_kernel(kernel_size){}
    #ifdef ANALYSIS
        count_flOPs+=25; 
    #endif
    float kernel[5][5] = { 
        {1/256.0f,  4/256.0f,  6/256.0f,  4/256.0f, 1/256.0f},
        {4/256.0f, 16/256.0f, 24/256.0f, 16/256.0f, 4/256.0f},
        {6/256.0f, 24/256.0f, 36/256.0f, 24/256.0f, 6/256.0f},
        {4/256.0f, 16/256.0f, 24/256.0f, 16/256.0f, 4/256.0f},
        {1/256.0f,  4/256.0f,  6/256.0f,  4/256.0f, 1/256.0f}
    }; 

    //initialize the new Image as random noise
    uint8_t *Is = (uint8_t *) malloc(output_size * output_size * 3); 
    #ifdef ANALYSIS
        count_iOPs+=4; 
    #endif

    //initialize the image as random noise
    for (int i = 0; i < output_size * output_size * 3; i++) {
        Is[i] = rand() % 256;
        #ifdef ANALYSIS
            count_iOPs+=3; 
        #endif
    }
    
    int width, height, channels;
    // the last arg determines the channel number, 
    // this should be enough to downsample
    // Ia needs to be divisible by 2 * levels
    uint8_t *Ia = stbi_load(input_path, &width, &height, &channels, 3); 

    uint8_t ** Ga = gaussian_pyramid(Ia, 5, width, height, kernel);
    uint8_t ** Gs = gaussian_pyramid(Is, 5, output_size, output_size, kernel); 

    int level_dim_a[NUM_LEVELS]; 
    create_pyramid_shapes(level_dim_a, width); 

    int level_dim_s[NUM_LEVELS]; 
    create_pyramid_shapes(level_dim_s, output_size);

    //printf("Starting main loop \n");
    for(int level = 4; level >= 0; level--)
    { 
        #ifdef ANALYSIS
            count_iOPs+=2;
        #endif
        int dim_s = level_dim_s[level]; 

        uint8_t *Gs_lvl = Gs[level]; 
        uint8_t *Ga_lvl = Ga[level]; 


        for (int x = 0; x < level_dim_s[level]; x++) {
            #ifdef ANALYSIS
                count_iOPs+=2;
            #endif
            for (int y = 0; y < level_dim_s[level]; y++) {
                #ifdef ANALYSIS
                    count_iOPs+=8;
                #endif

               Pair best = find_best_match(
                    Ga, Gs, level, x, y,
                    level_dim_a, level_dim_s, 
                    neighborhood_size, upper_neighborhood_size
                );

                int idx1 = 3*(x*dim_s + y); 
                int idx2 = 3*(best.x * level_dim_a[level] + best.y); 
                


                Gs_lvl[idx1++] = Ga_lvl[idx2++]; 
                Gs_lvl[idx1++] = Ga_lvl[idx2++]; 
                Gs_lvl[idx1] = Ga_lvl[idx2]; 
            }
        }        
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

    printf("Number of iOPs = %lu\nNumber of flOPs = %lu\nNumber of conversions = %lu\nTOTAL COST = %lu\n", count_iOPs,count_flOPs,count_conversions, count_iOPs+count_flOPs+count_conversions);

    stbi_write_jpg("../src/output/synthesized_v4.jpg", output_size, output_size, 3, synthesized, 100);
    return 0;
}