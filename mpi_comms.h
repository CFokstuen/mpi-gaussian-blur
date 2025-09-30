/**
 * @file    mpi_comms.h
 * @author  Carl Fokstuen (220124191)
 * @course  COSC530 - Parallel and Distributed Computing
 * @assign  Assignment 5 - Everything is blurry
 * @date    September 30, 2025
 *
 * @brief   The header file for the MPI communication function in the  parallel
 *          Gaussian blur.
 * @details This file declares functions for 1. work distribution across
 *          processes, 2. binary tree topology, 3. tree-based image
 *          distribution, and 4. processed image collection. The tree topology
 *          enables for parallel communication during distribution, reducing any
 *          bottleneck at process `0` compared to a star topology type.
 */

#ifndef MPI_COMMS_H
#define MPI_COMMS_H

#include <mpi.h>
#include "qdbmp.h"

/* =====================================================================
 * WORK DISTRIBUTION
 * =====================================================================
 */

/**
 * Calculates how many rows each process should handle for an even distribution.
 */
void calculateWorkDistribution(int total_height, int num_procs, int rank,
                               int *start_row, int *num_rows);

/* =====================================================================
 * BINARY TREE TOPOLOGY
 * =====================================================================
 */

/**
 * Calculates the parent process in a binary tree topology.
 */
int getTreeParent(int rank);

/**
 * Calculates the left and right children processes within a binary tree
 * topology.
 */
void getTreeChildren(int rank, int num_procs, int *left_child,
                     int *right_child);

/* =====================================================================
 * IMAGE DISTRIBUTION AND COLLECTION
 * =====================================================================
 */

/**
 * Distributes the image parts to the processes usingthe binary tree topology.
 */
BMP* distributeImageData(BMP *bmp, int rank, int num_procs,
                         int kernel_origin);

/**
 * Collects processed image parts from all worker processes.
 */
BMP* collectImageData(BMP *local_bmp, int rank, int num_procs, 
                      int width, int height);

#endif /* MPI_COMMS_H */