# Compiler and flags
CC = gcc
CDEFS =
CFLAGS = -O0 -g $(INCLUDE_DIRS) $(CDEFS)
LIBS = -lrt -lm

# Source and header files
HFILES = $(wildcard *.h)
CFILES = $(wildcard *.c)

# Object file directory
BUILD_DIR = build
OBJS = $(patsubst %.c, $(BUILD_DIR)/%.o, $(CFILES))

# Default target
all: $(BUILD_DIR) capture

# Ensure build directory exists
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)
	mkdir -p Negative Orignal

# Linking final executable
capture: $(OBJS)
	$(CC) $(LDFLAGS) $(CFLAGS) -o $@ $(OBJS) $(LIBS)

# Compile source files to build/ directory
$(BUILD_DIR)/%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean rules
clean:
	-rm -f $(BUILD_DIR)/*.o *.d
	-rm -f ./frames/*.pgm ./Blur/*.ppm ./Diff/*.ppm ./Dublicate/*.ppm ./Negative/*.ppm ./Orignal/*.ppm
	-rm -f capture

distclean: clean
	-rm -rf $(BUILD_DIR)
