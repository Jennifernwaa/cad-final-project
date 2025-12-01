// streaming.c
// Compile with: gcc -O2 -static streaming.c -o streaming
// Single-file implementation of streaming memory access used for performance/testing comparisons.

// Provides printf for output so the program can report results and error messages.
#include <stdio.h>
// Provides malloc and free for dynamic memory allocation.
#include <stdlib.h>

// Define the number of integers to allocate and process.
// 2 million integers = approximately 8MB of data.
// Chosen large enough to exceed typical small caches so accesses stream.
#define ARRAY_SIZE 2000000

// Pointer to the integer array allocated on the heap.
// Declared at file scope so it is not placed on the stack.
int *array;

// Main entry point: allocates array, performs streaming access, and prints checksum for verification.
int main() {
    // Allocate ARRAY_SIZE integers on the heap and cast the void pointer to int pointer.
    // Multiplying by sizeof(int) ensures the allocation size is correct on any platform.
    array = (int*)malloc(ARRAY_SIZE * sizeof(int));
    // Check whether malloc succeeded and returned a valid pointer.
    // Robust programs must handle allocation failures gracefully.
    if (array == NULL) {
        // Print a diagnostic message to indicate the failure.
        printf("Failed to allocate memory\n");
        // Return a non-zero exit code to signal an error to the caller.
        return 1;
    }

    // Initialize Array
    // Perform a single sequential pass to write each element.
    // Sequential writes allocate pages and warm the memory to avoid page faults later.
    for (long i = 0; i < ARRAY_SIZE; i++) {
        // Store the loop index into the array element to create a known pattern.
        // Casting to int ensures the stored type matches the array element type.
        array[i] = (int)i;
    }

    // Informational output indicating initialization is complete and streaming will start.
    // Helpful when running long experiments to track progress.
    printf("--- Initialization Done. Starting Stream... ---\n");

    // Stream Data
    // Initialize an accumulator to hold the running sum as a checksum.
    long sum = 0;
    // Iterate sequentially over the entire array to perform reads in order.
    // Reading each element exactly once stresses memory bandwidth and cache behavior.
    // This is the measured workload whose performance is being evaluated.
    for (long i = 0; i < ARRAY_SIZE; i++) {
        // Add the current element to the accumulator to prevent the compiler from optimizing away the reads.
        // Also produces a simple checksum for validation.
        sum += array[i];
    }
    
    // Print the computed sum so external test harnesses can verify computation occurred.
    // Ensures the program has an observable side effect.
    printf("Streaming sum: %ld\n", sum);

    // Free the previously allocated heap memory to avoid leaks.
    free(array);
    // Return success to the operating system.
    return 0;
}