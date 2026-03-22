# COSC530 – Assignment 5: "Everything is blurry" (MPI Gaussian Blur)

Parallel Gaussian blur implementation in **C** using **MPI**, featuring **binary-tree topology** for distributing and collecting image data.

> **Platform note:** Unix-like systems only (Linux HPC nodes, macOS with an MPI toolchain). Requires `make`, `mpicc`, and `mpirun`.

---

## Table of Contents
- [Project Overview](#project-overview)
- [Repository Structure](#repository-structure)
- [How It Works](#how-it-works)
- [Build Instructions](#build-instructions)
- [Usage](#usage)
- [Output](#output)
- [Notes / Troubleshooting](#notes--troubleshooting)
- [Credits](#credits)

---

## Project Overview

Applies a **Gaussian blur** to bitmap images in parallel using **MPI**.

Key features:
- Gaussian kernel generation from a user-supplied **sigma (standard deviation)**
- Parallel convolution across multiple MPI processes
- **Binary tree topology** for distributing image segments and collecting results
- Kernel visualisation written to `output/kernel.bmp`

---

## Repository Structure

```
.
├── gaussian_mpi.c          # Main MPI program
├── gaussian_Lib.c/.h       # Kernel generation, convolution, bitmap utilities
├── mpi_comms.c/.h          # Tree-topology MPI communication
├── qdbmp.c/.h              # BMP read/write library
├── makefile
├── images/
│   ├── pencils.bmp
│   └── pencils_large.bmp
├── output/                 # Created automatically; holds results
└── testing scripts.txt     # Example mpirun commands
```

---

## How It Works

1. **Argument parsing & MPI init**
   ```
   gaussian_mpi <input.bmp> <output.bmp> <sigma>
   ```

2. **Kernel generation** — A Gaussian kernel is derived from `sigma`; kernel size is computed automatically.

3. **Image distribution (tree topology)** — Rank 0 reads the full BMP and distributes subregions down the binary tree. Halo (overlap) rows are included so each process can convolve correctly at its boundaries.

4. **Local convolution** — Each process applies Gaussian convolution to its local segment.

5. **Trim overlap** — Halo rows are stripped so the final assembly contains no duplicated blurred rows.

6. **Collect results (tree topology)** — Segments travel back up the tree to rank 0, which writes the final output BMP.

---

## Build Instructions

```bash
# Build
make

# Remove build artefacts and executables
make clean

# Remove everything including generated BMP outputs
make clean_all
```

---

## Usage

```bash
mpirun -np <num_procs> ./gaussian_mpi <input.bmp> <output.bmp> <sigma>
```

**Example:**
```bash
mpirun -np 12 ./gaussian_mpi images/pencils.bmp output/pencils_sigma20.bmp 20
```

See `testing scripts.txt` for sigma sweeps and process-scaling examples.

---

## Output

| File | Description |
|---|---|
| `output/<your_output>.bmp` | Blurred image |
| `output/kernel.bmp` | Kernel visualisation |

---

## Images / Results

> GitHub can render PNG/JPG inline reliably. BMP rendering may be inconsistent — convert to PNG and update links below if needed.

**Input (small)**
![pencils.bmp](images/pencils.bmp)

**Input (large)**
![pencils_large.bmp](images/pencils_large.bmp)

---

## Notes / Troubleshooting

- **MPI runtime error** — Verify your MPI installation and that `mpirun` matches the `mpicc` used to build.
- **sigma ≤ 0** — The program exits with an error; sigma must be a positive value.
- **BMP images not rendering on GitHub** — Export to PNG and update the image links above.

---

## Credits

- **Author:** Carl Fokstuen
- QDBMP library included (`qdbmp.c/.h`)
- Some structure adapted from COSC530 starter materials (per file headers)
