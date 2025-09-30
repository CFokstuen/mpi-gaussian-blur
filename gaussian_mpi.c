/**
 * @file    gaussian_mpi.c
 * @author  Carl Fokstuen (220124191)
 * @course  COSC530 - Parallel and Distributed Computing
 * @assign  Assignment 5 - Everything is blurry
 * @date    September 30, 2025
 *
 * @brief   Parallel implementation of the Gaussian blur using MPI with the tree
 *          topology.
 * @details This program applies Gaussian blur to bitmap images using MPI for
 *          parallel processing. Moreover, process 0 reads from the input and
 *          then distributes its parts to worker processes via a binary tree
 *          topology. Each process applies a convolution to its assigned part,
 *          then results are collected via the tree back to process 0 for output
 * @note    General code structure (single proces) has been adapted from the
 *          starter code provided in COSC530's assessment materials.
 */

#include <mpi.h>
#include "gaussian_Lib.h"
#include "mpi_comms.h"

#define KERNEL_DIMENSION_SD 3
#define KERNEL_BITMAP_FILENAME "output/kernel.bmp"

/* =====================================================================
 * MAIN PROGRAM
 * =====================================================================
 */

/**
 * The main program for the parallel Gaussian blur using MPI. It coordinates
 * image distribution, convolutions, and the collection of results.
 */
int
main(int argc, char *argv[])
{
    // Image and bitmaps structures
    BMP *bmp = NULL;
    BMP *new_bmp = NULL;
    BMP *local_bmp = NULL;
    BMP *local_result = NULL;
    BMP *trimmed_result = NULL;

    // Kernel and colour parameters
    float colour_max, kernel_max;
    int i;
    int width, height;
    float sd, kernel_dim, origin;
    float **kernel;

    // MPI communication variables
    int rank, num_procs;
    double start_time, end_time;

    // Work distribution parameters
    int start_row, num_rows;
    int local_width, local_height;

    /* ================================================================
     * MPI INITIALISATION AND VALIDATION
     * ================================================================
     */

    // Initialises the MPI environment and then gets the processes information
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &num_procs);

    // Validates command-line arguments
    if (argc != 4)
    {
        if (rank == 0)
        {
            fprintf(stderr,
                   "Usage: %s <input file> <output file> <standard deviation>\n",
                   argv[0]);
        }
        MPI_Finalize();
        return 1;
    }

    // Parses and then validates a standard deviation parameter
    sd = atof(argv[3]);
    if (sd <= 0)
    {
        if (rank == 0)
        {
            fprintf(stderr, "Error: Standard deviation must be positive\n");
        }
        MPI_Finalize();
        return 1;
    }

    /* ================================================================
     * GAUSSIAN KERNEL GENERATION
     * ================================================================
     */

    // Calculates the kernel dimensions based on the standard deviation
    kernel_dim = (2 * (KERNEL_DIMENSION_SD * sd)) + 1;
    origin = KERNEL_DIMENSION_SD * sd;

    // Allocates memory for the Gaussian kernel - required for all processes
    kernel = (float **)malloc((int)kernel_dim * sizeof(float *));
    if (kernel == NULL)
    {
        fprintf(stderr, "Process %d: Memory allocation failed for kernel\n",
                rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    for (i = 0; i < kernel_dim; i++)
    {
        kernel[i] = (float *)malloc((int)kernel_dim * sizeof(float));
        if (kernel[i] == NULL)
        {
            fprintf(stderr,
                   "Process %d: Memory allocation failed for kernel row %d\n",
                   rank, i);
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
    }

    /* Generates the Gaussian kernel's values where all processes compute the
     * identical kernel.
     */
    generateGaussianKernel(kernel, (int)kernel_dim, sd, (int)origin,
                          &kernel_max, &colour_max);

    /* ================================================================
     * ROOT PROCESSFOR IMAGE LOADING AND INITIALISATION
     * ================================================================
     */

    if (rank == 0)
    {
        // Creates a visualisation of the Gaussian's kernel
        bitmapFromSquareMatrix(kernel, KERNEL_BITMAP_FILENAME,
                              (int)kernel_dim, kernel_max, 0, 255);

        // Loads the input image from the file
        bmp = BMP_ReadFile(argv[1]);
        if (BMP_GetError() != BMP_OK)
        {
            fprintf(stderr, "Error reading input file: %s\n",
                   BMP_GetErrorDescription());
            MPI_Abort(MPI_COMM_WORLD, 1);
        }

        // Extracts and displays the image's properties
        width = BMP_GetWidth(bmp);
        height = BMP_GetHeight(bmp);

        printf("Image dimensions: %dx%d\n", width, height);
        printf("Kernel size: %dx%d (SD=%.1f)\n", (int)kernel_dim,
               (int)kernel_dim, sd);
        printf("Using %d MPI processes\n", num_procs);
    }

    // Broadcasts the image's dimensions to all worker processes
    MPI_Bcast(&width, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&height, 1, MPI_INT, 0, MPI_COMM_WORLD);

    /* ================================================================
     * WORK DISTRIBUTION AND IMAGE PROCESSING
     * ================================================================
     */

    // Calculates each process's part of the image
    calculateWorkDistribution(height, num_procs, rank, &start_row, &num_rows);

    // Synchronises all processes and then begins timing
    MPI_Barrier(MPI_COMM_WORLD);
    start_time = MPI_Wtime();

    // Distributes the image's data using the binary tree topology
    local_bmp = distributeImageData(bmp, rank, num_procs, (int)origin);

    if (local_bmp == NULL)
    {
        fprintf(stderr, "Process %d: Failed to receive image portion\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    /* Extracts the dimensions of any local parts which includes any overlapping
     * regions
     */
    local_width = BMP_GetWidth(local_bmp);
    local_height = BMP_GetHeight(local_bmp);

    // Allocates the output bitmap for the local convolution's result
    local_result = BMP_Create(local_width, local_height, 24);
    if (local_result == NULL)
    {
        fprintf(stderr,
               "Process %d: Failed to create output bitmap\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    // Applies a Gaussian convolution to the local image part
    applyConvolution(kernel, (int)kernel_dim, origin, colour_max,
                    local_bmp, local_result);

    /* ================================================================
     * OVERLAP TRIMMING AND RESULTS EXTRACTION
     * ================================================================
     */

	// Calculates the top overlap when extracting the trimmed results
    int overlap_top = (start_row > 0) ? (int)origin : 0;

    // Creates a bitmap for any non-overlapping result parts
    trimmed_result = BMP_Create(local_width, num_rows, 24);

    if (trimmed_result == NULL)
    {
        fprintf(stderr, "Process %d: Failed to create trimmed result\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    // Extracts any non-overlapping pixels from the local result
    for (int y = 0; y < num_rows; y++)
    {
        for (int x = 0; x < local_width; x++)
        {
            unsigned char r, g, b;
            // Reads from the offset position to skip the top overlap region
            BMP_GetPixelRGB(local_result, x, overlap_top + y, &r, &g, &b);
            BMP_SetPixelRGB(trimmed_result, x, y, r, g, b);
        }
    }

    /* ================================================================
     * RESULTS COLLECTION AND OUTPUT
     * ================================================================
     */

    // Collects the processed results using a tree topology
    new_bmp = collectImageData(trimmed_result, rank, num_procs, width, height);

    // Synchronises all processes and the end timing
    MPI_Barrier(MPI_COMM_WORLD);
    end_time = MPI_Wtime();

    // Root process writes the final output and then reports performance
    if (rank == 0)
    {
        if (new_bmp != NULL)
        {
            BMP_WriteFile(new_bmp, argv[2]);
            if (BMP_GetError() != BMP_OK)
            {
                fprintf(stderr, "Error writing output file: %s\n",
                       BMP_GetErrorDescription());
            }
            else
            {
                printf("Output written to: %s\n", argv[2]);
            }
        }
        else
        {
            fprintf(stderr, "Error: Failed to create output image\n");
        }

        printf("Time spent processing: %.6f seconds\n", end_time - start_time);
    }

    /* ================================================================
     * MEMORY CLEANUP AND MPI FINALISATION
     * ================================================================
     */

    // Free bitmap structures
    if (bmp != NULL)
    {
        BMP_Free(bmp);
    }
    if (new_bmp != NULL)
    {
        BMP_Free(new_bmp);
    }
    if (local_bmp != NULL)
    {
        BMP_Free(local_bmp);
    }
    if (local_result != NULL)
    {
        BMP_Free(local_result);
    }
    if (trimmed_result != NULL)
    {
        BMP_Free(trimmed_result);
    }

    // Free kernel memory
    for (i = 0; i < kernel_dim; i++)
    {
        free(kernel[i]);
    }
    free(kernel);

    // Finalises the MPI environment
    MPI_Finalize();

    return 0;
}