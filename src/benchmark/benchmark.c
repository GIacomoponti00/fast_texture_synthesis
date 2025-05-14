#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include "tsc_x86.h"
#include "../v2.c"

#define NUM_REPEATS 10
#define CYCLES_REQUIRED 1e6

#define INPUT_LEN 64
#define CHANNELS 3

double f = 2.4; 

//change function declaration depending on the version you want to test
double benchmark(uint8_t *(*func)(const char*), const char * input_path) {
    myInt64 cycles[NUM_REPEATS];
    int num_runs = 1;
    myInt64 start, total_cycles;

    // Calibration: Increase num_runs until cycles exceed threshold
    while (num_runs < (1 << 14)) {
        start = start_tsc();
        for (int i = 0; i < num_runs; i++) {
            uint8_t *synthesized = func(input_path);
            //does this overhead impact the cycles?
            free(synthesized); 
        } 
        total_cycles = stop_tsc(start);
        if (total_cycles >= CYCLES_REQUIRED) break;
        num_runs *= 2;
    }

    printf("Number of runs: %d \n", num_runs); 
    
    // Measure with the determined num_runs
    for (int i = 0; i < NUM_REPEATS; i++) {
        printf("Repeat number: %d \n", i); 

        start = start_tsc();
        for (int j = 0; j < num_runs; j++){
            uint8_t *is = func(input_path);
            //does this overhead impact the cycles?
            free(is); 

        }
        cycles[i] = stop_tsc(start) / num_runs; // Normalize by num_runs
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
    for (int i = 0; i < 3; i ++)
    {    
        
        printf("Benchmarking for size: %d \n", 128);
        double cycles = benchmark(synthesize_texture, "../input/input_color.jpg");
        printf("Cycles: %f \n", cycles);
        printf("Seconds: %f \n", cycles / (f * 1e9));  
        
    }
}
