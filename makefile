# Makefile for Everything is blurry

# Compiler and flags
COMPILER = mpicc
CFLAGS = -Wall -pedantic

# Object files and build artifacts
BUILD_DIR = build

# Generated output images
OUTPUT_DIR = output

# Object files for library components
COBJS = $(BUILD_DIR)/gaussian_Lib.o $(BUILD_DIR)/mpi_comms.o $(BUILD_DIR)/qdbmp.o

# Executable targets
CEXES = gaussian_mpi

# Default target, builds all executables
all: directories ${CEXES}

# Creates the required directory structure
directories:
	@mkdir -p $(BUILD_DIR) $(OUTPUT_DIR)

# Links the main executable with all object files
gaussian_mpi: gaussian_mpi.c ${COBJS}
	${COMPILER} ${CFLAGS} gaussian_mpi.c ${COBJS} -o $(BUILD_DIR)/gaussian_mpi -lm

# Compiles source files to object files
$(BUILD_DIR)/%.o: %.c %.h makefile
	${COMPILER} ${CFLAGS} -lm $< -c -o $@

# Removes build artifacts and executables
clean:
	rm -rf $(BUILD_DIR) ${CEXES}
	rm -f *~ $(OUTPUT_DIR)/kernel.bmp

# Removes all build artifacts and output images
clean_all: clean
	rm -f $(OUTPUT_DIR)/*.bmp

# Tests the run with 4 processes on small image
run: ${CEXES}
	mpirun -np 4 ./gaussian_mpi images/pencils.bmp $(OUTPUT_DIR)/output_blur.bmp 4

# Tests the run with 8 processes on large image
run_large: ${CEXES}
	mpirun -np 8 ./gaussian_mpi images/pencils_large.bmp $(OUTPUT_DIR)/output_blur_large.bmp 7