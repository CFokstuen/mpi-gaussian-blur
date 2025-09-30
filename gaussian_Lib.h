/**
 * @file    gaussian_Lib.h
 * @author  Carl Fokstuen (220124191)
 * @course  COSC530 - Parallel and Distributed Computing
 * @assign  Assignment 5 - Everything is blurry
 * @date    September 30, 2025
 *
 * @brief   The header file for the Gaussian blur utility.
 * @details This file declares functions for 1. Gaussian kernel generation,
 *          2. HSV-style colour gradient computation, 3. bitmap conversions
 *          from matrices, and 4. convolutions for image processing.
 * @note    Functions based on starter code provided in COSC530's course
 *          materials.
 */

#ifndef GAUSSIAN_LIB_H
#define GAUSSIAN_LIB_H

#include "qdbmp.h"
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

/* =====================================================================
 * GAUSSIAN KERNEL
 * =====================================================================
 */

/**
 * Generates a Gaussian kernel for blurring/blurriness.
 */
void generateGaussianKernel(float **kernel, int kernel_dim, float sd,
                            int origin, float *kernel_max,
                            float *colour_max);

/* =====================================================================
 * COLOUR GRADIENT FUNCTIONS
 * =====================================================================
 */

/**
 * Produces an RGB colour using the HSV-style colour wheel, and maps input
 * value `x` between `min` and `max` to a colour gradient.
 */
void GroundColorMix(double *color, double x, double min, double max);

/* =====================================================================
 * BITMAP CONVERSION AND OUTPUT
 * =====================================================================
 */

/**
 * Builds a bitmap image from a square matrix using a colour gradient mapping.
 */
void bitmapFromSquareMatrix(float **mat, const char *filename, int mat_dim,
                            float mat_max, float colour_min,
                            float colour_max);

/* =====================================================================
 * CONVOLUTION
 * =====================================================================
 */

/**
 * Applies a convolution using a kernel to an input bitmap, while the output
 * bitmap stores the convoluted result within pixel values.
 */
void applyConvolution(float **kernel, int kernel_dim, float kernel_origin,
                      float colour_max, BMP *old_bmp, BMP *new_bmp);

#endif /* GAUSSIAN_LIB_H */