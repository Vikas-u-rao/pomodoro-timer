# Compiler
CC = gcc

# Compiler flags
CFLAGS = -std=c99 -Wall -Wextra

# Raylib flags (platform-specific)
ifeq ($(OS),Windows_NT)
    RAYLIB_LIBS = -lraylib -lopengl32 -lgdi32 -lwinmm
else
    UNAME_S := $(shell uname -s)
    ifeq ($(UNAME_S),Linux)
        RAYLIB_LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
    endif
    ifeq ($(UNAME_S),Darwin)
        RAYLIB_LIBS = -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
    endif
endif

# Target executable name
TARGET = pomodoro_raylib

# Source file
SOURCE = src/pomodoro_raylib.c

# Default target - build Raylib version
all: $(TARGET)

# Build the Raylib executable
$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCE) $(RAYLIB_LIBS)

# Build for Windows (add .exe extension)
windows: $(SOURCE)
	$(CC) $(CFLAGS) -o $(TARGET).exe $(SOURCE) $(RAYLIB_LIBS)

# Clean build artifacts and data files
clean:
	rm -f $(TARGET) $(TARGET).exe tasks.dat report.csv settings.dat

# Clean only executables (keep data)
clean-build:
	rm -f $(TARGET) $(TARGET).exe

# Run the program
run: $(TARGET)
	./$(TARGET)

# Install Raylib dependencies (info only)
install-deps-ubuntu:
	@echo "Raylib: sudo apt-get install libraylib-dev"

install-deps-fedora:
	@echo "Raylib: sudo dnf install raylib-devel"

install-deps-macos:
	@echo "Raylib: brew install raylib"

install-deps-windows:
	@echo "Raylib: pacman -S mingw-w64-x86_64-raylib"

# Download raygui header
install-raygui:
	@echo "Downloading raygui.h..."
	curl -O https://raw.githubusercontent.com/raysan5/raygui/master/src/raygui.h

# Help target
help:
	@echo "Available targets:"
	@echo ""
	@echo "BUILD TARGETS:"
	@echo "  make              - Build the Raylib version (default)"
	@echo "  make windows      - Build for Windows (with .exe)"
	@echo ""
	@echo "RUN TARGETS:"
	@echo "  make run          - Build and run the application"
	@echo ""
	@echo "CLEAN TARGETS:"
	@echo "  make clean        - Remove all build artifacts and data files"
	@echo "  make clean-build  - Remove only executables (keep data)"
	@echo ""
	@echo "SETUP TARGETS:"
	@echo "  make install-deps-* - Show how to install dependencies"
	@echo "  make install-raygui - Download raygui.h header file"
	@echo "  make help         - Display this help message"

.PHONY: all windows clean clean-build run help install-deps-ubuntu install-deps-fedora install-deps-macos install-deps-windows install-raygui

