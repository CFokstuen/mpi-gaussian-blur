# COSC530 – Assignment 5: “Everything is blurry” (MPI Gaussian Blur)

Parallel Gaussian blur implementation in **C** using **MPI**, featuring **binary-tree (tree topology)** distribution/collection of image data.

**Platform note:** This project is intended to be built and run on **Unix-like systems only** (e.g., Linux HPC nodes, macOS with MPI toolchain). The provided build/run workflow assumes standard Unix tooling (`make`, `mpicc`, `mpirun`).

---

## Table of Contents
- [Project Overview](#project-overview)
- [Unix-Only Requirements](#unix-only-requirements)
- [Repository Structure](#repository-structure)
- [How It Works (High Level)](#how-it-works-high-level)
- [Build Instructions (Unix)](#build-instructions-unix)
- [Run Instructions (Unix)](#run-instructions-unix)
- [Testing / Example Commands](#testing--example-commands)
- [Output](#output)
- [Images / Results (add your two images here)](#images--results-add-your-two-images-here)
- [Notes / Troubleshooting](#notes--troubleshooting)
- [Credits](#credits)

---

## Project Overview

This project applies a **Gaussian blur** to bitmap images in parallel using **MPI**.

Key features:
- **Gaussian kernel generation** based on a provided **standard deviation (sigma)**.
- **Parallel convolution** across multiple MPI processes.
- **Binary tree topology** used to distribute and collect image segments.
- Kernel visualization written to:
  - `output/kernel.bmp`

---

## Unix-Only Requirements

This repository assumes a Unix-like environment. You’ll need:

- A Unix-like OS (Linux recommended; macOS also works if MPI is installed)
- `make`
- An MPI implementation that provides:
  - `mpicc`
  - `mpirun` (or `srun` on SLURM-based clusters)
- A working C toolchain (typically installed with your MPI distribution)

> Windows is not a supported target for this project as-is (the Makefile and expected tooling are Unix-oriented).

---

## Repository Structure

- `gaussian_mpi.c`  
  Main MPI program: parses arguments, generates kernel, distributes image data, performs convolution, trims overlap, and collects results.

- `gaussian_Lib.c` / `gaussian_Lib.h`  
  Gaussian kernel generation, color mapping utilities, bitmap creation from matrices, and convolution helper functions.

- `mpi_comms.c` / `mpi_comms.h`  
  MPI communication utilities (tree distribution/collection).

- `qdbmp.c` / `qdbmp.h`  
  BMP read/write helper library.

- `makefile`  
  Build + helper targets (`all`, `clean`, `clean_all`, `run`, `run_large`).

- `images/`  
  Input images:
  - `images/pencils.bmp`
  - `images/pencils_large.bmp`

- `output/`  
  Created automatically; holds results and kernel visualization.

- `testing scripts.txt`  
  A set of example `mpirun` commands for different sigmas and process counts.

---

## How It Works (High Level)

1. **MPI init** and argument validation:
   ```bash
   gaussian_mpi <input file> <output file> <standard deviation>
   ```

2. **Kernel generation**  
   A Gaussian kernel is generated from `sd` (sigma). Kernel size is computed from sigma.

3. **Image distribution (tree topology)**  
   Rank 0 reads the full BMP and distributes subregions down a binary tree. Overlap (halo) rows are included so each process can convolve correctly at its boundaries.

4. **Local convolution**  
   Each process applies Gaussian convolution to its local bitmap segment.

5. **Trim overlap**  
   Overlap rows are removed so the final assembly does not duplicate blurred rows.

6. **Collect results (tree topology)**  
   Pieces are collected up the tree to rank 0, then rank 0 writes the final output BMP.

---

## Build Instructions (Unix)

### Build
```bash
make
```

This creates:
- `build/gaussian_mpi`
- `build/*.o`
- `output/` directory (if missing)

### Clean
```bash
make clean
```

### Clean everything (including generated BMP outputs)
```bash
make clean_all
```

---

## Run Instructions (Unix)

### Usage
```bash
mpirun -np <num_procs> build/gaussian_mpi <input.bmp> <output.bmp> <sigma>
```

Example:
```bash
mpirun -np 12 build/gaussian_mpi images/pencils.bmp output/pencils_sigma20.bmp 20
```

### On SLURM clusters (optional pattern)
Some systems prefer `srun`:
```bash
srun -n 12 build/gaussian_mpi images/pencils.bmp output/pencils_sigma20.bmp 20
```

---

## Testing / Example Commands

See `testing scripts.txt` for more, including sigma sweeps and process scaling tests.

A few examples:

```bash
mpirun -np 12 build/gaussian_mpi images/pencils.bmp output/pencils_sigma2.bmp 2
mpirun -np 12 build/gaussian_mpi images/pencils.bmp output/pencils_sigma7.bmp 7
mpirun -np 12 build/gaussian_mpi images/pencils.bmp output/pencils_sigma20.bmp 20
```

---

## Output

Generated files (typical):
- Blurred image output you specify (e.g., `output/pencils_sigma20.bmp`)
- Kernel visualization:
  - `output/kernel.bmp`

---

## Images / Results (add your two images here)

Put your images in the repo (common choice: `images/` or `output/`) and update the paths below.

### Image 1
![Image 1 - description goes here](images/REPLACE_WITH_IMAGE_1.bmp)

### Image 2
![Image 2 - description goes here](output/REPLACE_WITH_IMAGE_2.bmp)

> Note: GitHub reliably renders PNG/JPG inline. BMP rendering may be inconsistent in README display. If the images don’t show, export them to `.png` and update the links.

---

## Notes / Troubleshooting

- If you see an MPI runtime error, verify your MPI installation and that `mpirun` matches the `mpicc` you used to build.
- If `sigma <= 0`, the program exits with an error (sigma must be positive).
- The Makefile and commands assume Unix path conventions and shell utilities.

---

## Credits

- Author: Carl Fokstuen  
- QDBMP library included (`
