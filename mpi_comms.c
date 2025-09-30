/**
 * @file    mpi_comms.c
 * @author  Carl Fokstuen (220124191)
 * @course  COSC530 - Parallel and Distributed Computing
 * @assign  Assignment 5 - Everything is blurry
 * @date    September 30, 2025
 *
 * @brief   MPI communication functions for processing parallel Gaussian blurs.
 * @details This file implements a binary tree topology for image distribution
 *          and collection. Moreover, the tree structure enables for parallel
 *          communication where process `0` sends to its children, that then
 *          forwards to their children, rather than process `0` communicating
 *          with all of the workers directly. This reduces any communication
 *          bottlenecks where large process counts exist.
 */

#include "mpi_comms.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* =====================================================================
 * WORK DISTRIBUTION
 * =====================================================================
 */

/**
 * Calculates how many rows each process should be able to handle for an even
 * distribution.
 */
void
calculateWorkDistribution(int total_height, int num_procs, int rank,
                         int *start_row, int *num_rows)
{
    int base_rows = total_height / num_procs;
    int remainder = total_height % num_procs;

    // Distributes the remainder rows to first 'remainder' processes for balance
    if (rank < remainder)
    {
        *num_rows = base_rows + 1;
        *start_row = rank * (*num_rows);
    }
    else
    {
        *num_rows = base_rows;
        *start_row = remainder * (base_rows + 1) +
                     (rank - remainder) * base_rows;
    }
}

/* =====================================================================
 * BINARY TREE TOPOLOGY
 * =====================================================================
 */

/**
 * Calculates the parent process within the binary tree topology.
 */
int
getTreeParent(int rank)
{
    if (rank == 0)
    {
        return -1;  // The root has no parent
    }
    return (rank - 1) / 2;
}

/**
 * Calculates the left and right children processes within the binary tree's
 * topology.
 */
void
getTreeChildren(int rank, int num_procs, int *left_child, int *right_child)
{
    *left_child = 2 * rank + 1;
    *right_child = 2 * rank + 2;

    // Validates the children's existence against the total process' count
    if (*left_child >= num_procs)
    {
        *left_child = -1;
    }
    if (*right_child >= num_procs)
    {
        *right_child = -1;
    }
}

/* =====================================================================
 * IMAGE TRANSFER
 * =====================================================================
 */

/**
 * Sends an image part to another process with dimensions AND pixel data.
 */
static void
sendImagePortion(BMP *bmp, int dest, int start_row, int num_rows, int width)
{
    int i, j;
    unsigned char r, g, b;
    int row_size = width * 3;  // RGB = 3 bytes per pixel
    unsigned char *buffer = (unsigned char *)malloc(row_size * num_rows);

    if (buffer == NULL)
    {
        fprintf(stderr, "Memory allocation failed in sendImagePart\n");
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    // Packs the pixel's data row-major into a buffer
    for (i = 0; i < num_rows; i++)
    {
        for (j = 0; j < width; j++)
        {
            BMP_GetPixelRGB(bmp, j, start_row + i, &r, &g, &b);
            buffer[i * row_size + j * 3] = r;
            buffer[i * row_size + j * 3 + 1] = g;
            buffer[i * row_size + j * 3 + 2] = b;
        }
    }

    // Sends the dimensions first, and then pixel data within a single message
    MPI_Send(&width, 1, MPI_INT, dest, 0, MPI_COMM_WORLD);
    MPI_Send(&num_rows, 1, MPI_INT, dest, 0, MPI_COMM_WORLD);
    MPI_Send(buffer, row_size * num_rows, MPI_UNSIGNED_CHAR, dest, 0,
             MPI_COMM_WORLD);

    free(buffer);
}

/**
 * Receives an image part from another process, then reconstructs the bitmap,
 * and creates a new BMP structure that's sized to received the dimensions.
 */
static BMP*
receiveImagePortion(int source)
{
    int width, height;
    int i, j;
    BMP *bmp;
    int row_size;
    unsigned char *buffer;

    // Receives the dimensions to then allocate the correctly-sized structures
    MPI_Recv(&width, 1, MPI_INT, source, 0, MPI_COMM_WORLD,
             MPI_STATUS_IGNORE);
    MPI_Recv(&height, 1, MPI_INT, source, 0, MPI_COMM_WORLD,
             MPI_STATUS_IGNORE);

    // Creates a bitmap that matches the received dimensions
    bmp = BMP_Create(width, height, 24);
    if (bmp == NULL)
    {
        fprintf(stderr, "Failed to create bitmap in receiveImagePortion\n");
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    // Receives and then unpacks the pixel's data
    row_size = width * 3;
    buffer = (unsigned char *)malloc(row_size * height);
    if (buffer == NULL)
    {
        fprintf(stderr, "Memory allocation failed in receiveImagePortion\n");
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    MPI_Recv(buffer, row_size * height, MPI_UNSIGNED_CHAR, source, 0,
             MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    // Unpacks a buffer into a BMP structure
    for (i = 0; i < height; i++)
    {
        for (j = 0; j < width; j++)
        {
            BMP_SetPixelRGB(bmp, j, i,
                          buffer[i * row_size + j * 3],
                          buffer[i * row_size + j * 3 + 1],
                          buffer[i * row_size + j * 3 + 2]);
        }
    }

    free(buffer);
    return bmp;
}

/* =====================================================================
 * SUBTREE RANGE CALCULATION
 * =====================================================================
 */

/**
 * a recursive calculation of the row range required for a process's entire
 * subtree.
 */
static void
calculateSubtreeRange(int rank, int num_procs, int total_height,
                     int *subtree_start, int *subtree_end)
{
    int start, rows;

    // Calculates the process's assigned work
    calculateWorkDistribution(total_height, num_procs, rank, &start, &rows);

    *subtree_start = start;
    *subtree_end = start + rows;

    /* Recursively includes the children's ranges to determine the full
     * subtree's extent.
     */
    int left_child = 2 * rank + 1;
    int right_child = 2 * rank + 2;

    if (left_child < num_procs)
    {
        int child_start, child_end;
        calculateSubtreeRange(left_child, num_procs, total_height,
                            &child_start, &child_end);
        // Extends the subtree's end if the left child requires more rows
        if (child_end > *subtree_end)
        {
            *subtree_end = child_end;
        }
    }

    if (right_child < num_procs)
    {
        int child_start, child_end;
        calculateSubtreeRange(right_child, num_procs, total_height,
                            &child_start, &child_end);
        // Extends the subtree's end if the right child requires more rows
        if (child_end > *subtree_end)
        {
            *subtree_end = child_end;
        }
    }
}

/* =====================================================================
 * TREE-BASED DISTRIBUTION
 * =====================================================================
 */

/**
 * Distributes the image's part using a binary tree topology for parallel
 * communication.
 */
BMP*
distributeImageData(BMP *bmp, int rank, int num_procs, int kernel_origin)
{
    int width, height;
    int start_row, num_rows;
    BMP *local_bmp = NULL;
    BMP *subtree_bmp = NULL;
    int left_child, right_child;

    /* Broadcasts the image's dimensions to all processes for calculating
     * coordinates.
     */
    if (rank == 0)
    {
        width = BMP_GetWidth(bmp);
        height = BMP_GetHeight(bmp);
    }
    MPI_Bcast(&width, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&height, 1, MPI_INT, 0, MPI_COMM_WORLD);

    // Determines this process's assigned work rows
    calculateWorkDistribution(height, num_procs, rank, &start_row, &num_rows);

    // Identifies the children within the binary tree's topology
    getTreeChildren(rank, num_procs, &left_child, &right_child);

    if (rank == 0)
    {
        /* The root process initiates the tree's distribution to it's direct
         * children.
         */

        if (left_child != -1)
        {
            int subtree_start, subtree_end;
            calculateSubtreeRange(left_child, num_procs, height,
                                &subtree_start, &subtree_end);
            int subtree_rows = subtree_end - subtree_start;

            // Adds an overlap for any convoluted boundary conditions (left)
            int overlap_top = (subtree_start > 0) ? kernel_origin : 0;
            int overlap_bottom = (subtree_end < height) ? kernel_origin : 0;

            sendImagePortion(bmp, left_child,
                           subtree_start - overlap_top,
                           subtree_rows + overlap_top + overlap_bottom,
                           width);
        }

        if (right_child != -1)
        {
            int subtree_start, subtree_end;
            calculateSubtreeRange(right_child, num_procs, height,
                                &subtree_start, &subtree_end);
            int subtree_rows = subtree_end - subtree_start;

            // Adds an overlap for any convoluted boundary conditions (right)
            int overlap_top = (subtree_start > 0) ? kernel_origin : 0;
            int overlap_bottom = (subtree_end < height) ? kernel_origin : 0;

            sendImagePortion(bmp, right_child,
                           subtree_start - overlap_top,
                           subtree_rows + overlap_top + overlap_bottom,
                           width);
        }

        // Extracts the part directly from the source image
        int overlap_top = 0; // The root starts at row 0,without top overlapping
        int overlap_bottom = (start_row + num_rows < height)
                              ? kernel_origin : 0;

        local_bmp = BMP_Create(width, num_rows + overlap_top +
                               overlap_bottom, 24);
        for (int i = 0; i < num_rows + overlap_bottom; i++)
        {
            for (int j = 0; j < width; j++)
            {
                unsigned char r, g, b;
                BMP_GetPixelRGB(bmp, j, i, &r, &g, &b);
                BMP_SetPixelRGB(local_bmp, j, i, r, g, b);
            }
        }
    }
    else
    {
        /* The non-root process receives the subtree data and then forwards it
         * to the children.
         */

        int parent = getTreeParent(rank);
        subtree_bmp = receiveImagePortion(parent);

        // Calculates the row's range for this process's subtree
        int subtree_start, subtree_end;
        calculateSubtreeRange(rank, num_procs, height, &subtree_start,
                              &subtree_end);
        int subtree_overlap_top = (subtree_start > 0) ? kernel_origin : 0;

        // Forwards the left child's subtree data
        if (left_child != -1)
        {
            int child_subtree_start, child_subtree_end;
            calculateSubtreeRange(left_child, num_procs, height,
                                &child_subtree_start, &child_subtree_end);
            int child_rows = child_subtree_end - child_subtree_start;

            int child_overlap_top = (child_subtree_start > 0)
                                     ? kernel_origin : 0;
            int child_overlap_bottom = (child_subtree_end < height)
                                        ? kernel_origin : 0;

            // Calculates the offset within the received subtree's bitmap
            int offset = (child_subtree_start - subtree_start) +
                        subtree_overlap_top - child_overlap_top;

            sendImagePortion(subtree_bmp, left_child, offset,
                           child_rows + child_overlap_top +
                           child_overlap_bottom,
                           width);
        }

        // Forwards the right child's subtree data
        if (right_child != -1)
        {
            int child_subtree_start, child_subtree_end;
            calculateSubtreeRange(right_child, num_procs, height,
                                &child_subtree_start, &child_subtree_end);
            int child_rows = child_subtree_end - child_subtree_start;

            int child_overlap_top = (child_subtree_start > 0)
                                     ? kernel_origin : 0;
            int child_overlap_bottom = (child_subtree_end < height)
                                        ? kernel_origin : 0;

            // Calculates the offset within the received subtree's bitmap
            int offset = (child_subtree_start - subtree_start) +
                        subtree_overlap_top - child_overlap_top;

            sendImagePortion(subtree_bmp, right_child, offset,
                           child_rows + child_overlap_top +
                                        child_overlap_bottom,
                           width);
        }

        // Extracts its own part from the received subtree data
        int my_overlap_top = (start_row > 0) ? kernel_origin : 0;
        int my_overlap_bottom = (start_row + num_rows < height)
                                 ? kernel_origin : 0;

        local_bmp = BMP_Create(width, num_rows + my_overlap_top +
                               my_overlap_bottom, 24);

        /* Calculates where this process's data starts within the subtree's
         * bitmap.
         */
        int offset_in_subtree = (start_row - subtree_start) +
                               subtree_overlap_top - my_overlap_top;

        for (int i = 0; i < num_rows + my_overlap_top + my_overlap_bottom; i++)
        {
            for (int j = 0; j < width; j++)
            {
                unsigned char r, g, b;
                BMP_GetPixelRGB(subtree_bmp, j, offset_in_subtree +
                                i, &r, &g, &b);
                BMP_SetPixelRGB(local_bmp, j, i, r, g, b);
            }
        }

        BMP_Free(subtree_bmp);
    }

    return local_bmp;
}

/* =====================================================================
 * IMAGE COLLECTION
 * =====================================================================
 */

/**
 * Collects the processed image parts from all worker processes, and uses a
 * direct communication to the root since the image's data must be placed at
 * specific coordinates and cannot be aggregated via a tree-like reduction
 * operation.
 */
BMP*
collectImageData(BMP *local_bmp, int rank, int num_procs, int width,
                int height)
{
    BMP *result_bmp = NULL;
    int start_row, num_rows;
    int i, j;

    // Determines the process's row assignment within the final image
    calculateWorkDistribution(height, num_procs, rank, &start_row, &num_rows);

    if (rank == 0)
    {
        // The root process creates a final image and the collects from workers
        result_bmp = BMP_Create(width, height, 24);

        // Copies its own processed rows into a final image
        for (i = 0; i < num_rows; i++)
        {
            for (j = 0; j < width; j++)
            {
                unsigned char r, g, b;
                BMP_GetPixelRGB(local_bmp, j, i, &r, &g, &b);
                BMP_SetPixelRGB(result_bmp, j, start_row + i, r, g, b);
            }
        }

        /* Receives and the places each worker's processed rows at the correct
         * position.
         */
        for (int p = 1; p < num_procs; p++)
        {
            int p_start, p_rows;
            calculateWorkDistribution(height, num_procs, p, &p_start, &p_rows);

            BMP *proc_bmp = receiveImagePortion(p);

            for (i = 0; i < p_rows; i++)
            {
                for (j = 0; j < width; j++)
                {
                    unsigned char r, g, b;
                    BMP_GetPixelRGB(proc_bmp, j, i, &r, &g, &b);
                    BMP_SetPixelRGB(result_bmp, j, p_start + i, r, g, b);
                }
            }
            BMP_Free(proc_bmp);
        }
    }
    else
    {
        // Worker process' send processed rows directly to the root
        sendImagePortion(local_bmp, 0, 0, num_rows, width);
    }

    return result_bmp;
}