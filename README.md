# MPI Gaussian Blur

## Overview

This C program applies a Gaussian blur to BMP images using the Message Passing Interface (MPI). Rank 0 distributes horizontal strips through a binary tree. Each process filters its strip, then sends the finished rows directly to rank 0 for assembly.

## Author

- **Carl Fokstuen**

## Features

- Adjustable blur strength using the standard deviation (sigma)
- Parallel convolution with overlapping rows at process boundaries
- A colour visualisation of the Gaussian kernel in `output/kernel.bmp`
- Two sample images for comparing blur strength and processing time

## Requirements

- A Unix-like environment with Make and a C compiler
- An MPI implementation providing `mpicc` and `mpirun`
- The C maths library (`libm`)

## Compilation

```sh
make
```

Run commands from the repository root. Make creates `build/` and `output/` and places the executable in `build/gaussian_mpi`.

## Usage

```sh
mpirun -np <processes> ./build/gaussian_mpi <input.bmp> <output.bmp> <sigma>
```

### Parameters

| Argument | Meaning |
| --- | --- |
| `processes` | Number of MPI processes, including rank 0 |
| `input.bmp` | Source bitmap |
| `output.bmp` | Destination for the blurred image |
| `sigma` | Standard deviation in pixels. Use a positive integer. Larger values produce a stronger blur. |

### Examples

```sh
# Compare two blur strengths on the smaller image
mpirun -np 4 ./build/gaussian_mpi images/pencils.bmp output/pencils_sigma2.bmp 2
mpirun -np 4 ./build/gaussian_mpi images/pencils.bmp output/pencils_sigma7.bmp 7

# Process the larger image with eight processes
mpirun -np 8 ./build/gaussian_mpi images/pencils_large.bmp output/large_sigma15.bmp 15
```

### Sample Images

**Small input, 518 × 346 pixels**

![Small pencil image](images/pencils.bmp)

**Large input, 5184 × 3456 pixels**

![Large pencil image](images/pencils_large.bmp)

## File Structure

```text
.
├── gaussian_mpi.c       # MPI initialisation, filtering and output
├── gaussian_Lib.c       # Gaussian kernel and convolution
├── gaussian_Lib.h       # Image processing interface
├── mpi_comms.c          # Row distribution and collection
├── mpi_comms.h          # Communication interface
├── qdbmp.c              # BMP library
├── qdbmp.h              # BMP library interface
├── images/
│   ├── pencils.bmp
│   └── pencils_large.bmp
├── makefile
├── testing scripts.txt  # Additional MPI runs
├── demo-script.txt      # Walkthrough of the distribution algorithm
└── README.md
```

## Algorithm

1. Each process builds a Gaussian kernel with a radius of three times sigma.
2. Rank 0 reads the bitmap and saves a visualisation of the kernel.
3. Each parent forwards the rows needed by its children and their descendants.
4. Each process filters its assigned rows using neighbouring rows for context.
5. Processes trim the overlap and send their completed strips directly to rank 0.
6. Rank 0 places the strips at their original row offsets and saves the result.

## Example Output

For the first example, the program reports the following values along with the processing time.

```text
Image dimensions: 518x346
Kernel size: 13x13 (SD=2.0)
Using 4 MPI processes
Output written to: output/pencils_sigma2.bmp
```

## Implementation Details

For integer sigma, the kernel is a square with side length `6 × sigma + 1`. At sigma 2, each interior pixel uses a 13 × 13 neighbourhood. A process therefore needs six extra rows at each internal boundary.

The image distribution uses a binary tree. For a process of rank `r`, the child ranks are `2r + 1` and `2r + 2` when those ranks exist.

## Technical Notes

- Use the direct `mpirun` commands above. The makefile's `run` and `run_large` targets look for the executable in the repository root.
- Choose a process count that leaves each strip at least as many rows as the kernel radius.
- Each run replaces `output/kernel.bmp`. Save a copy before changing sigma to compare kernels.
- The Gaussian routines adapt starter code. Bitmap handling uses Chai Braudo's [QDBMP](https://qdbmp.sourceforge.net/) library under the MIT licence.

## Cleaning Up

```sh
make clean       # Remove build files, backup files and output/kernel.bmp
make clean_all   # Also remove all BMP files in output/
```

## Testing

Compare a single-process run with a four-process run using identical inputs.

```sh
mpirun -np 1 ./build/gaussian_mpi images/pencils.bmp output/one.bmp 2
mpirun -np 4 ./build/gaussian_mpi images/pencils.bmp output/four.bmp 2
cmp output/one.bmp output/four.bmp
```

A silent `cmp` with exit status 0 indicates byte-for-byte agreement. See `testing scripts.txt` for more examples.
