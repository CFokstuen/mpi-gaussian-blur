/**
 * @file    gaussian_Lib.c
 * @author  Carl Fokstuen (220124191)
 * @course  COSC530 - Parallel and Distributed Computing
 * @assign  Assignment 5 - Everything is blurry
 * @date    September 30, 2025
 *
 * @brief   This file contains the utility functions for Gaussian blur
            operations.
 * @details This file implements 1. A Gaussian kernel generation, 2. HSV-style
 *          colour gradient computations, 3. bitmap conversions from matrices,
 *          and 4. convolutions for image processing.
 * @note    The core algorithms as they relate to `generateGaussianKernel`,
 *          `GroundColorMix`, `bitmapFromSquareMatrix`, and `applyConvolution`
 *          functions have been adapted from the starter code provided in
 *          COSC530's assessment materials.
 */

#include "gaussian_Lib.h"

/* =====================================================================
 * GAUSSIAN KERNEL GENERATION
 * =====================================================================
 */

/**
 * Generates a Gaussian kernel for blur operations.
 */
void
generateGaussianKernel(float **kernel, int kernel_dim, float sd, int origin,
                       float *kernel_max, float *colour_max)
{
    int i, j;

    // Initialises maximum values
    *colour_max = 0;
    *kernel_max = 0;

    // Calculates each kernel's element utilising the Gaussian function
    for (i = 0; i < kernel_dim; i++)
    {
        double x_dist = abs(origin - i);
        for (j = 0; j < kernel_dim; j++)
        {
            // Calculates the Gaussian's value at position `x`, `y`
            double y_dist = abs(origin - j);
            double sqrt_term = sqrt(2.0 * M_PI * pow(sd, 2.0));
            double exp_term =
                exp(-((pow(x_dist, 2.0) +
                       pow(y_dist, 2.0)) / (2.0 * pow(sd, 2.0))));

            kernel[i][j] = (1.0 / (sqrt_term)) * exp_term;

            // Tracks the maximum kernel value for normalisation
            if (kernel[i][j] > *kernel_max)
            {
                *kernel_max = kernel[i][j];
            }

            // Accumulates the colour maximum for any later normalisation
            *colour_max = *colour_max + (kernel[i][j] * 255.0);
        }
    }
}

/* =====================================================================
 * COLOUR GRADIENT FUNCTIONS
 * =====================================================================
 */

/**
 * Produces a RGB colour using HSV-style colour mapping, and maps the input's
 * value of `x` between the `min` and `max` to a colour gradient.
 */
void
GroundColorMix(double *color, double x, double min, double max)
{
    // Calculates the interpolation slopes for the linear transitions of colour
    double posSlope = (max - min) / 60;
    double negSlope = (min - max) / 60;

    // Colour wheel segments which maps a value to its RGB components
    if (x < 60)
    {
        color[0] = max;                              // Red is maximum
        color[1] = posSlope * x + min;               // Green is increasing
        color[2] = min;                              // Blue is minimum
        return;
    }
    else if (x < 120)
    {
        color[0] = negSlope * x + 2.0 * max + min;   // Red is decreasing
        color[1] = max;                              // Green is maximum
        color[2] = min;                              // Blue is minimum
        return;
    }
    else if (x < 180)
    {
        color[0] = min;                              // Red is minimum
        color[1] = max;                              // Green is maximum
        color[2] = posSlope * x - 2.0 * max + min;   // Blue is increasing
        return;
    }
    else if (x < 240)
    {
        color[0] = min;                              // Red is minimum
        color[1] = negSlope * x + 4.0 * max + min;   // Green is decreasing
        color[2] = max;                              // Blue is maximum
        return;
    }
    else if (x < 300)
    {
        color[0] = posSlope * x - 4.0 * max + min;   // Red is increasing
        color[1] = min;                              // Green is minimum
        color[2] = max;                              // Blue is maximum
        return;
    }
    else
    {
        color[0] = max;                              // Red is maximum
        color[1] = min;                              // Green is minimum
        color[2] = negSlope * x + 6 * max;           // Blue is decreasing
        return;
    }
}

/* =====================================================================
 * BITMAP CONVERSION
 * =====================================================================
 */

/**
 * Builds a bitmap image from the square matrix using the the qdbmp library, and
 * applies a colour gradient map to its matrix values.
 */
void
bitmapFromSquareMatrix(float **mat, const char *filename, int mat_dim,
                       float mat_max, float colour_min, float colour_max)
{
    double current_colour[3];
    int i, j;
    BMP *mat_out;

    // Creates a new 24-bit bitmap
    mat_out = BMP_Create(mat_dim, mat_dim, 24);

    for (i = 0; i < mat_dim; i++)
    {
        for (j = 0; j < mat_dim; j++)
        {
            // Normalises the matrix values to the colour gradient
            double curVal = colour_max - (((mat[i][j]) / mat_max) * colour_max);
            GroundColorMix(current_colour, curVal, colour_min, colour_max);
            BMP_SetPixelRGB(mat_out, j, i, current_colour[0],
                           current_colour[1], current_colour[2]);
        }
    }

    // Writes the bitmap to file and then frees its resources
    BMP_WriteFile(mat_out, filename);
    BMP_Free(mat_out);
}

/* =====================================================================
 * CONVOLUTION OPERATIONS
 * =====================================================================
 */

/**
 * Applies a convolution using a supplied kernel to a input bitmap.
 */
void
applyConvolution(float **kernel, int kernel_dim, float kernel_origin,
                 float colour_max, BMP *old_bmp, BMP *new_bmp)
{
    // Variable declarations for processing pixels
    unsigned char r, g, b;
    int x, y;
    unsigned int width, height;
    int kernel_start_x, kernel_start_y, kernel_end_x, kernel_end_y;
    int img_start_x, img_start_y;
    int kernel_x, kernel_y, img_x, img_y;
    float r_val = 0;
    float g_val = 0;
    float b_val = 0;

    // Extracts the source's image dimensions
    width = BMP_GetWidth(old_bmp);
    height = BMP_GetHeight(old_bmp);

    // Processes each pixel within the image
    for (x = 0; x < width; ++x)
    {
        for (y = 0; y < height; ++y)
        {
            // Resets RGB values for the current pixel
            r_val = 0;
            g_val = 0;
            b_val = 0;

            // Calculates a kernel and  the image starting positions
            if (x >= (kernel_origin))
            {
                kernel_start_x = 0;
                img_start_x = x - (kernel_origin);
            }
            else
            {
                kernel_start_x = kernel_origin - x;
                img_start_x = 0;
            }

            if (y >= (kernel_origin))
            {
                kernel_start_y = 0;
                img_start_y = y - (kernel_origin);
            }
            else
            {
                kernel_start_y = kernel_origin - y;
                img_start_y = 0;
            }

            // Calculates the kernel's ending positions based on boundaries
            if (width - x < (kernel_origin))
            {
                kernel_end_x = kernel_origin + (width - x);
            }
            else
            {
                kernel_end_x = kernel_dim;
            }

            if (height - y < (kernel_origin))
            {
                kernel_end_y = kernel_origin + (height - y);
            }
            else
            {
                kernel_end_y = kernel_dim;
            }

            /* Applies a convolution that multiplies and accumulates the kernel
             * weights with pixels.
             */
            for (kernel_x = kernel_start_x, img_x = img_start_x;
                 kernel_x < kernel_end_x; kernel_x++, img_x++)
            {
                for (kernel_y = kernel_start_y, img_y = img_start_y;
                     kernel_y < kernel_end_y; kernel_y++, img_y++)
                {
                    BMP_GetPixelRGB(old_bmp, img_x, img_y, &r, &g, &b);
                    r_val = r_val + (r * kernel[kernel_x][kernel_y]);
                    b_val = b_val + (b * kernel[kernel_x][kernel_y]);
                    g_val = g_val + (g * kernel[kernel_x][kernel_y]);
                }
            }

            // Normalises the values for the correct colour intensity
            r_val = (r_val / colour_max) * 255;
            g_val = (g_val / colour_max) * 255;
            b_val = (b_val / colour_max) * 255;

            // Writes the computed pixel to the output's image
            BMP_SetPixelRGB(new_bmp, x, y, round(r_val), round(g_val),
                           round(b_val));
        }
    }
}