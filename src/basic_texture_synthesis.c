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


//helpers for gaussia pyramid, doing it inplace for now
void gaussian_blur(uint8_t *input, int width, int height, uint8_t *output)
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

// downsample by 2, this works!
void downsample(uint8_t *input, int output_width, int output_height, uint8_t *output)
{
    for(int x = 0; x < output_width; x++)
    {
        for(int y = 0; y < output_height; y++)
        {
            // take every 2 pixels
            output[y *(output_width) + x] = input[(2 * y* output_width) + (2*x)]; 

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
    pyramid[0] = (uint8_t *) malloc(image_size * sizeof(uint8_t)); 
    for (int i = 0; i < image_size; i++)
    {
        pyramid[0][i] = image[i]; 

    }


    //for every level we need to blur and downsample
    for (int i = 1; i < levels; i++)
    {

        uint8_t *blurred_image = (uint8_t *)malloc(image_size * sizeof(uint8_t));
        gaussian_blur(image, width, height, blurred_image); 

        width /= 2; 
        height /= 2; 

        image_size = width * height; 

        uint8_t *downsampled_image = (uint8_t *)malloc(image_size * sizeof(uint8_t)); 

        downsample(image, width, height, blurred_image);

        pyramid[i] = (uint8_t *) malloc(image_size * sizeof(uint8_t)); 

        //assign matrix
        for (int j = 0; j < image_size; j++)
        {
            pyramid[i][j] = image[j]; 

        }
    }


    return pyramid;
}




//input image
int main(){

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
    // Ia needs to be divisible by 2 * levels
    uint8_t *Ia = stbi_load("input1.jpg", &width, &height, &channels, 1); 

    uint8_t ** Ga = gaussian_pyramid(Ia, 5, width, height);


    for (int i = 0; i < 5; i++) {
        char filename[64]; // buffer for filename
        sprintf(filename, "pyramid_level%d.jpg", i); // generate filename like pyramid_level0.jpg, pyramid_level1.jpg, etc.

        //printf("Saving %s (size %d x %d)\n", filename, width/(1 << i), height/(1 << i));
        stbi_write_jpg(filename, width/(1 << i), height/(1 << i), 1, Ga[i], width/(1 << i));
    }
    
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



