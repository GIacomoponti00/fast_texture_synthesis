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


// tuple/pair struct 
typedef struct { 
    int i; 
    int j; 

} Pair; 

//----------------constants---------------------//
const int neighborhood_size = 5;
const int upper_neighborhood_size = 3;
int image_size = 0; 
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

    printf("Total pair for neighborhood: %d \n", tot_pairs);

    //instantiate and fill neighborhood 
    Pair *neighborhood = (Pair *) malloc(tot_pairs * sizeof(Pair));

    int idx = 0; 
    for(int i = (-half_size + 1); i < 0; i++)
    {
        for(int j = (-half_size+1); j < (half_size+1); j++)
        { 
                neighborhood[idx].i = i;
                neighborhood[idx].j = j;
                idx++;
        }
    }

    for(int j = (-half_size + 1); j < 0; j++)
    { 
            neighborhood[idx].i = 0;
            neighborhood[idx].j = j;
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

    printf("Total pair for upper neighborhood: %d \n", tot_pairs);

    //instantiate and fill neighborhood 
    Pair *neighborhood = (Pair *) malloc(tot_pairs * sizeof(Pair));

    int idx = 0; 
    for(int i = (-half_size + 1); i < (half_size + 1); i++)
    {
        for(int j = (-half_size+1); j < (half_size+1); j++)
        { 
                neighborhood[idx].i = i;
                neighborhood[idx].j = j;
                idx++;
        }
    }
    
    return neighborhood;
    
}


// TODO: build the gaussian pyramid, pyramid should be a list of images
uint8_t **gaussian_pyramid(uint8_t *image, int levels, int image_size)
{ 

    //pyramid is set as pointer to pointer to image
    uint8_t **pyramid = (uint8_t **)malloc(levels * sizeof(uint8_t *)); 

    //first level is input image
    pyramid[0] = (uint8_t *) malloc(image_size * sizeof(uint8_t)); 
    for (int i = 0; i < image_size; i++)
    {
        pyramid[0][i] = image[i]; 

    }

    //for every level we need to blur and downsample
    for (int i = 1; i < levels; i++)
    {

    }


    return pyramid;
}


//helpers for gaussia pyramid
void gaussian_blur(uint8_t *input, uint8_t *output, int width, int height)
{

    //iterate over all pixels of the image
    for (int x = 0; x < width; x++)
    { 
        for(int y = 0; y < height; y++)
        {

            float sum = 0.0f; 

            //kernel contribution to the pixel
            for (int ky = -2; ky <= 2; ky++) {
                for (int kx = -2; kx <= 2; kx++) {
                    //the correct idea should be to wrap around since we are generating the same texture
                    // but maybe can also be done with zero padding
                    int iy = (y + ky + height) % height; 
                    int ix = (x + kx + width) % width;
                    sum += input[iy * width + ix] * kernel[ky + 2][kx + 2];
                }
            }

            //clip 
            if (sum < 0.0f) sum = 0.0f;
            if (sum > 255.0f) sum = 255.0f;

            output[y * width + x] = (uint8_t)(sum);
        }
    }

}


void downsample()
{

}



//input image
int main(int output_size){

    normalize_kernel();
 
    //initialize the new Image as random noise
    uint8_t *Is = (uint8_t *)malloc(output_size * output_size * sizeof(uint8_t)); 

    if (Is == NULL) {
        printf("Memory allocation failed!\n");
        exit(1);
    }

    //initialize the image as random noise
    for (int i = 0; i < output_size * output_size; i++) {
        Is[i] = rand() % 256;
    }


    // load image Ia
    int width, height, channels;
    // the last arg determines the channel number, 
    // this should be enough to downsample
    uint8_t *Ia = stbi_load("input1.jpg", &width, &height, &channels, 1); 

    image_size = width * height;

    uint8_t *blurred_Ia = (uint8_t *)malloc(image_size * sizeof(uint8_t)); 

    gaussian_blur(Ia, blurred_Ia, width, height); 

    //here for debugging, blurring works
    stbi_write_jpg("blurred_output.jpg", width, height, 1, blurred_Ia, width);

    
    return 0; 

    
    if (Ia == NULL) {
        printf("Failed to load image! \n") ;
        return 1;
    }

    // this image is RBG 
    printf("Loaded image with width: %d, heigth: %d \n", width, height); 

    Pair *neighborhood_coords = build_neighborhood_coords(neighborhood_size);

    if (neighborhood_coords == NULL) {
        printf("Failed to build neighborhood coordinates! \n") ;
        return 1;
    }
    
    Pair *upper_neighborhood_coords = build_upper_neighborhood_coords(upper_neighborhood_size);
    

    stbi_image_free(Ia);

    return 0;
}



