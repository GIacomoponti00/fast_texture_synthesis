#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>

// I think this define needs to be specified 
// otherwise we get linker errors
#define STB_IMAGE_IMPLEMENTATION
#include "../include/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../include/stb_image_write.h"


//# define DEBUG


// tuple/pair struct 
typedef struct { 
    int x; 
    int y; 

} Pair; 

//----------------constants---------------------//
const int neighborhood_size = 9; 
const int upper_neighborhood_size = 3;
//hardcoded need to be computed from sizes!!
const int neighborhood_pairs = 40;
const int upper_neighborhood_pairs = 9; 

const int L__ = 5;


int image_size = 0; 

int output_size = 128;
//kernel
float kernel[5][5] = { 
    {1, 4, 6, 4, 1},
    {4, 16, 24, 16, 4},
    {6, 24, 36, 24, 6},
    {4, 16, 24, 16, 4},
    {1, 4, 6, 4, 1}
}; 
//normalize the kernel
void normalize_kernel(){
    
    for(int i = 0; i < 5; i++)
    {
        for (int j = 0; j < 5; j++)
        {
            kernel[i][j] /= 256.0;  
        }
    }
}
//----------------constants---------------------//

//fill the neighborhood
Pair *build_neighborhood_coords(int neighborhood_size)
{ 

    //rounded down
    int half_size = (neighborhood_size / 2); 
    //tot entries, needs to be checked
    int tot_pairs = (half_size) * (2*half_size + 1) + (half_size); 

    //printf("Total pair for neighborhood: %d \n", tot_pairs);

    //instantiate and fill neighborhood 
    Pair *neighborhood = (Pair *) malloc(tot_pairs * sizeof(Pair));

    int idx = 0; 
    for(int i = (-half_size); i < 0; i++)
    {
        for(int j = (-half_size); j < (half_size+1); j++)
        { 

                //printf("Coords: %d, %d \n", i, j);
                neighborhood[idx].x = i;
                neighborhood[idx].y = j;
                idx++;
        }
    }

    for(int j = (-half_size); j < 0; j++)
    { 
            //printf("Coords: %d, %d \n", 0, j);
            neighborhood[idx].x = 0;
            neighborhood[idx].y = j;
            idx++;
    }

    
    return neighborhood;
}

Pair *build_upper_neighborhood_coords(int neighborhood_size)
{ 

    //rounded down
    int half_size = (neighborhood_size / 2); 
    //tot entries, needs to be checked
    int tot_pairs = (2*half_size + 1) * (2*half_size + 1); 

    //printf("Total pair for upper neighborhood: %d \n", tot_pairs);

    //instantiate and fill neighborhood 
    Pair *upper_neighborhood = (Pair *) malloc(tot_pairs * sizeof(Pair));

    int idx = 0; 
    for(int i = (-half_size); i < (half_size+1); i++)
    {
        for(int j = (-half_size); j < (half_size+1); j++)
        { 
                //printf("Coords: %d, %d \n", i, j);
                upper_neighborhood[idx].x = i;
                upper_neighborhood[idx].y = j;
                idx++;
        }
    }
    
    return upper_neighborhood;
    
}


//helpers for gaussia pyramid, doing it inplace for now
void gaussian_blur(uint8_t *input, int width, int height, uint8_t *output)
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
                    for (int u=0;u<3;u++){
                        sum[u] += input[3*(iy * width + ix)+u] * kernel[ky + 2][kx + 2];
                    }
                }
            }

            

            for(int u=0;u<3;u++){
                if (sum[u] < 0.0f) sum[u] = 0.0f;//clip 
                if (sum[u] > 255.0f) sum[u] = 255.0f;//clip 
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
            for(int u=0;u<3;u++){
                output[3*(y *(output_width) + x)+ u] = input[3*((2 * y* 2 * output_width) + (2*x))+u]; 
            }

        }
    }
}



// TODO: build the gaussian pyramid, pyramid should be a list of images
uint8_t **gaussian_pyramid(uint8_t *image, int levels, int width, int height)
{ 

    int image_size = width * height; 

    //pyramid is set as pointer to pointer to image
    uint8_t **pyramid = (uint8_t **)malloc(levels * sizeof(uint8_t *)); 

    //first level is input image
    pyramid[0] = (uint8_t *) malloc(image_size * 3 * sizeof(uint8_t)); 
    for (int i = 0; i < image_size*3; i++)
    {
        pyramid[0][i] = image[i]; 

    }


    //for every level we need to blur and downsample
    for (int i = 1; i < levels; i++)
    {

        uint8_t *blurred_image = (uint8_t *)malloc(image_size *3* sizeof(uint8_t));
        gaussian_blur(pyramid[i-1], width, height, blurred_image); 

        width /= 2; 
        height /= 2; 

        image_size = width * height; 

        uint8_t *downsampled_image = (uint8_t *)malloc(image_size *3* sizeof(uint8_t)); 

        downsample(blurred_image, width, height, downsampled_image);

        pyramid[i] = (uint8_t *) malloc(image_size *3* sizeof(uint8_t)); 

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



//sum of squared differences
float  match_neighborhood(uint8_t *Na, uint8_t *Ns, int n_size){
    float sum = 0.0f;
    for (int i = 0; i < n_size*3; i++){
        float diff = (float)Na[i] - (float)Ns[i];
        sum+=diff*diff;
    }
    return sum;
}



// build neighborhood from gaussian pyramid G, (width, height) for level L 
// and neighborhood coordinates
uint8_t *build_neighborhood(uint8_t **G, int *level_dim, int level, int x, int y, 
                            Pair *neighborhood_coords, int neighborhood_size, Pair *upper_neighborhood_coords, 
                            int upper_neighborhood_size)
{

    
    #ifdef DEBUG 
        printf("Building neighborhood for coords: %d, %d at level: %d \n", x, y, level); 
    #endif

    int tot_size = neighborhood_pairs + (level < 4 ? 9 : 0);
    uint8_t *pixels = malloc(tot_size *3* sizeof(uint8_t));
 
    int w = level_dim[level]; 
    int h = w;
 
    
    //fill from current pyramid level  
    //needs to be changed

    for (int k=0; k < neighborhood_pairs; k++){
        int i = neighborhood_coords[k].x;
        int j = neighborhood_coords[k].y;
        int yy = (y+j+w)%w;
        int xx = (x+i+h)%h;
        for(int u=0; u<3;u++){
            pixels[3*k + u] = G[level][3*(xx*w + yy) + u];
        }
    }
 
    //fill from upper neighborhood
    if (level < 4){
        int wu = level_dim[level+1];
        int hu = level_dim[level+1];
        for (int n = 0; n<9; n++){
            int i = upper_neighborhood_coords[n].x;
            int j = upper_neighborhood_coords[n].y;
            int yy = ((y/2) + j + wu)%wu;
            int xx = ((x/2) + i + hu)%hu;
            for(int u=0;u<3;u++){
                pixels[(3*(n+neighborhood_pairs))+u] = G[level+1][3*(xx*wu + yy) + u];
            }
        }
    }
 
    return pixels;
 
 }


Pair find_best_match(uint8_t **Ga, uint8_t **Gs, int level, int xs, int ys, 
                        int* level_dim_a, int *level_dim_s, Pair *neighborhood,
                        int neighborhood_size, Pair *upper_neighborhood, int upper_neighborhood_size)                         
{

    
    #ifdef DEBUG 
        printf("Finding best match \n");
    #endif

    Pair best_pixel = {-1, -1};
    float C = INFINITY;

    // get target neighborhood
    uint8_t *Ns = build_neighborhood(Gs, level_dim_s, level, xs, ys,
                    neighborhood, neighborhood_size,
                    upper_neighborhood, upper_neighborhood_size);
    


    #ifdef DEBUG
        printf("Built neighborhood for coords: %d, %d ", xs, ys);  
    #endif

    const int total_size = neighborhood_pairs + (level < 4 ? 9 : 0);
    

    for (int x = 0; x < level_dim_a[level]; x++) {
        for (int y = 0; y < level_dim_a[level]; y++) {
        //get candidate neighborhood
        uint8_t *Na = build_neighborhood(Ga, level_dim_a, level, x, y,
                                neighborhood, neighborhood_size,
                                upper_neighborhood, upper_neighborhood_size);

        //compare neighborhoods
        float C_new = match_neighborhood(Na, Ns, total_size);

        //update best match
        if (C_new < C) {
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




//input image
int main(){

    normalize_kernel();

    //initialize the new Image as random noise
    uint8_t *Is = (uint8_t *)malloc(output_size * output_size *3* sizeof(uint8_t)); 

    if (Is == NULL) {
        printf("Memory allocation failed!\n");
        exit(1);
    }

    //initialize the image as random noise
    for (int i = 0; i < output_size * output_size*3; i++) {
        Is[i] = rand() % 256;
    }


    // load image Ia
    int width, height, channels;
    // the last arg determines the channel number, 
    // this should be enough to downsample
    // Ia needs to be divisible by 2 * levels
    uint8_t *Ia = stbi_load("input_color.jpg", &width, &height, &channels, 3); 

    uint8_t ** Ga = gaussian_pyramid(Ia, 5, width, height);
    uint8_t ** Gs = gaussian_pyramid(Is, 5, output_size, output_size); 

    int level_dim_a[] = {64, 32, 16, 8, 4};    
    int level_dim_s[] = {128, 64, 32, 16, 8}; 
    
    

    for (int i = 0; i < 5; i++) {
        char filename[64]; // buffer for filename
        sprintf(filename, "pyramid_level_random%d.jpg", i); // generate filename like pyramid_level0.jpg, pyramid_level1.jpg, etc.

        //printf("Saving %s (size %d x %d)\n", filename, width/(1 << i), height/(1 << i));
        stbi_write_jpg(filename, level_dim_a[i], level_dim_a[i], 3, Ga[i], 100);
    }
    
    if (Ia == NULL) {
        printf("Failed to load image! \n") ;
        return 1;
    }

    #ifdef DEBUG
    // this image is RBG 
        printf("Loaded image with width: %d, heigth: %d \n", width, height); 
    #endif

    Pair *neighborhood_coords = build_neighborhood_coords(neighborhood_size);

    #ifdef DEBUG
        printf("Printing neighborhood pairs: \n");
        for (int i = 0; i < 40; i++) {
            printf("Pair %d: (%d, %d)\n", i, neighborhood_coords[i].x, neighborhood_coords[i].y);
        }
    #endif

    if (neighborhood_coords == NULL) {
        printf("Failed to build neighborhood coordinates! \n") ;
        return 1;
    }
    
    Pair *upper_neighborhood_coords = build_upper_neighborhood_coords(upper_neighborhood_size);

    #ifdef DEBUG
        printf("Printing upper neighborhood pairs: \n");
        for (int i = 0; i < 9; i++) {
        printf("Pair %d: (%d, %d)\n", i, upper_neighborhood_coords[i].x, upper_neighborhood_coords[i].y);
    }
    #endif 
    
    for(int level = 4; level >= 0; level--)
    { 


        #ifdef DEBUG
            printf("Processing level %d with width: %d and height: %d \n", level, level_dim_a[level], level_dim_a[level]);  
        #endif 

        for (int x = 0; x < level_dim_s[level]; x++) {
            for (int y = 0; y < level_dim_s[level]; y++) {
                Pair best = find_best_match(
                    Ga, Gs, level, x, y,
                    level_dim_a, level_dim_s,
                    neighborhood_coords, neighborhood_size,
                    upper_neighborhood_coords, upper_neighborhood_size
                );

                #ifdef DEBUG 
                printf("Best match found!");
                #endif
                for(int u=0;u<3;u++){
                    Gs[level][3*(x*level_dim_s[level] + y)+u] = Ga[level][3*(best.x * level_dim_a[level] + best.y)+u];
                }
            }
        }
        
    }

    //stbi_image_free(Ia);
    stbi_write_jpg("synthesized2.jpg", 128, 128, 3, Gs[0], 100);

    return 0;
}



