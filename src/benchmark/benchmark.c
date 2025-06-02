#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include "tsc_x86.h"
#include "version_selector.h"

#ifdef V1
  #define VERSION_STR "v1"
#elif defined(V2)
  #define VERSION_STR "v2"
#elif defined(V3)
  #define VERSION_STR "v3"
#elif defined(V4)
  #define VERSION_STR "v4"
#elif defined(V5)
  #define VERSION_STR "v5"
#elif defined(V6)
  #define VERSION_STR "v6"
#else
  #define VERSION_STR "unknown"
#endif

#define NUM_REPEATS 3
#define CYCLES_REQUIRED 1e6

#define INPUT_LEN 64
#define CHANNELS 3

double f = 2.4; 

//change function declaration depending on the version you want to test
double benchmark(uint8_t *(*func)(const char*, int), const char * input_path, int output_size) {
    myInt64 cycles[NUM_REPEATS];
    int num_runs = 1;
    myInt64 start, end, total_cycles;

    // // Calibration: Increase num_runs until cycles exceed threshold
    // while (num_runs < (1 << 14)) {
    //     start = start_tsc();
    //     for (int i = 0; i < num_runs; i++) {
    //         uint8_t *synthesized = func(input_path);
    //         //does this overhead impact the cycles?
    //         free(synthesized); 
    //     } 
    //     total_cycles = stop_tsc(start);
    //     if (total_cycles >= CYCLES_REQUIRED) break;
    //     num_runs *= 2;
    // }

    // printf("Number of runs: %d \n", num_runs); 
    
    // Measure with the determined num_runs
    for (int i = 0; i < NUM_REPEATS; i++) {
        //printf("Repeat number: %d \n", i); 

        cycles[i] = 0; 

        // start = 0; 
        // end = 0; 
        for (int j = 0; j < num_runs; j++){

          start = start_tsc(); 
          uint8_t *is = func(input_path, output_size);
          end = stop_tsc(start); 

          cycles[i] += end; 

          free(is); 

        }
        cycles[i] /= num_runs; // Normalize by num_runs
    }
    
    // Sort the cycles array to find the median
    for (int i = 0; i < NUM_REPEATS - 1; i++) {
        for (int j = i + 1; j < NUM_REPEATS; j++) {
            if (cycles[i] > cycles[j]) {
                myInt64 temp = cycles[i];
                cycles[i] = cycles[j];
                cycles[j] = temp;
            }
        }
    }
    return (double) cycles[NUM_REPEATS / 2]; // Return median cycles
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <output_size>\n", argv[0]);
        return 1;
    }

    int output_size = atoi(argv[1]);
    char input_path[] = "../input/input_color.jpg";

    double cycles = benchmark(synthesize_texture, input_path, output_size);
    double seconds = cycles / (f * 1e9);

    printf("%s,%d,%.0f,%.6f\n", VERSION_STR, output_size, cycles, seconds);
    return 0;
}
