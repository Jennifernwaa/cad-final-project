// matrix_multiplication.c
// Compile with: gcc -O2 -static matrix_multiplication.c -o matrix_multiplication
// Single-file implementation of matrix multiplication used for performance/testing comparisons.

// Provides printf for output so the program can report checksum and prevent optimization.
#include <stdio.h>
// Provides standard library functions for potential future use.
#include <stdlib.h>

// Define the matrix size.
// 256 x 256 x sizeof(int) = 256KB per matrix, three matrices = 768KB total.
// Using a macro allows easy tuning of workload size.
#define N 256

// Static global array allocation to ensure contiguous memory layout for cache analysis.
int A[N][N];

// Static global array allocation to ensure contiguous memory layout for cache analysis.
int B[N][N];

// Static global array allocation to ensure contiguous memory layout for cache analysis.
int C[N][N];

// Main entry point: initializes matrices, performs multiplication, and prints checksum for verification.
int main() {
    // Loop indices declared up front to avoid repeated declarations in loops.
    int i, j, k;

    // Outer loop over rows of matrices.
    for (i = 0; i < N; i++) {
        // Inner loop over columns; initializes each element of the i-th row for A, B, and C.
        for (j = 0; j < N; j++) {
            // Deterministic initialization for A using simple function of indices to produce varied values.
            A[i][j] = i + j;
            // Deterministic initialization for B using different function of indices to avoid trivial results.
            B[i][j] = i - j;
            // Explicitly zero result matrix to ensure correct accumulation behavior in multiplication.
            C[i][j] = 0;
        }
    }

    // Informational output indicating initialization is complete and multiplication will start.
    // Helpful when running long experiments to track progress.
    printf("--- Initialization Done. Starting Multiplication... ---\n");

    // Outer loop over rows of result matrix C.
    for (i = 0; i < N; i++) {
        // Middle loop over shared dimension k; pulls elements from A's row i and B's row k repeatedly.
        // This loop order improves cache locality for row-major matrices.
        for (k = 0; k < N; k++) {
            // Inner loop over columns j of the result; updating C[i][j] accumulates contributions.
            for (j = 0; j < N; j++) {
                // Multiply-add accumulation: C[i][j] += A[i][k] * B[k][j].
                // This is the measured workload whose performance is being evaluated.
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }

    // Print a simple checksum so external test harnesses can verify computation occurred.
    // Printing one element ensures the compiler cannot optimize away the entire computation as dead code.
    printf("Result checksum (C[0][0]): %d\n", C[0][0]);

    // Return success to the operating system.
    return 0;
}