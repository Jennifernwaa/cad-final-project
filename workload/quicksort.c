// quicksort.c
// Compile with: gcc -O2 -static quicksort.c -o quicksort
// Single-file implementation of quicksort used for performance/testing comparisons.

// Provides printf for output so the program can report progress and checksum.
#include <stdio.h>
// Provides rand, srand and standard library utilities for initialization and reproducible randomness.
#include <stdlib.h>

// Define the number of elements to sort.
// 0.25 million integers = approximately 1MB of data.
// Using a macro allows easy tuning of workload size.
#define ARRAY_SIZE 250000

// Static global array allocation to ensure the data resides in BSS/data rather than stack.
// Avoids stack overflow for large arrays.
int array[ARRAY_SIZE];


// Swap two integers in-place.
// Needed by partition to reorder elements around the pivot.
void swap(int* a, int* b) {
    // Temporarily hold the value at a so we can overwrite it.
    int t = *a;
    // Move value from b into a to complete the first half of the swap.
    *a = *b;
    // Place the original value of a into b to finish the in-place swap.
    *b = t;
}

// Partition the subarray arr[low..high] around pivot arr[high].
// Returns the index of the pivot after partitioning.
// Partitioning is the core step of quicksort that ensures left side < pivot and right side >= pivot.
int partition(int arr[], int low, int high) {
    // Choose the last element as pivot; simple deterministic choice suitable for random data.
    int pivot = arr[high];
    // Index i tracks the boundary of elements less than the pivot.
    // Start before low so first increment places first smaller element at low.
    int i = (low - 1);
    // Iterate over the subarray and move elements smaller than pivot to the left partition.
    for (int j = low; j <= high - 1; j++) {
        // If current element is less than pivot, expand the left partition and swap it into place.
        if (arr[j] < pivot) {
            i++;
            // Maintain partition invariant by swapping.
            swap(&arr[i], &arr[j]);
        }
    }
    // Place pivot immediately after the last smaller element so pivot is in its final sorted position.
    swap(&arr[i + 1], &arr[high]);
    // Return the pivot's final index so recursive calls can sort the two partitions.
    return (i + 1);
}

// Recursive quicksort that sorts the subarray arr[low..high] in-place.
// Recursion terminates when subarray has zero or one element.
void quickSort(int arr[], int low, int high) {
    // Only proceed if there are at least two elements to sort.
    if (low < high) {
        // Partition the array and get pivot position.
        int pi = partition(arr, low, high);
        // Recursively sort elements before the pivot.
        quickSort(arr, low, pi - 1);
        // Recursively sort elements after the pivot.
        quickSort(arr, pi + 1, high);
    }
}


// Main entry point: prepares data, runs quicksort, and prints checksum for verification.
int main() {
    // Initialize Array
    // Seed the PRNG with a fixed value so each program run uses the same sequence of pseudo-random numbers.
    // This reproducibility is important for fair performance comparisons across different simulations and runs.
    srand(42);
    
    // Fill the global array with pseudo-random integers to simulate arbitrary input data.
    // Using rand() provides a fast deterministic workload generator for benchmarking.
    for (int i = 0; i < ARRAY_SIZE; i++) {
        array[i] = rand();
    }

    // Informational output indicating initialization is complete and sorting will start.
    // Helpful when running long experiments to track progress.
    printf("--- Initialization Done. Starting Sort... ---\n");

    // Invoke in-place quickSort on the entire array from index 0 to ARRAY_SIZE-1.
    // This is the measured workload whose performance is being evaluated.
    quickSort(array, 0, ARRAY_SIZE - 1);

    // Print a simple checksum so external test harnesses can verify sort occurred.
    // Printing first element ensures the compiler cannot optimize away the sort.
    printf("Sort checksum (array[0]): %d\n", array[0]);

    // Return success to the operating system.
    return 0;
}