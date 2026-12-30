# Kaleidoscope Painter

An interactive C++ drawing program uses OpenGL and GLUT to repeat brush strokes symmetrically and export a BMP.

## Getting started

Use a Windows C++ toolchain. Install a matching GLUT implementation with GL/glut.h, then link OpenGL32, GLU32 and GLUT. Keep the runtime DLL beside the executable if dynamically linked. Install the GLUT files separately.

## Project files

- Start with `src/main.cpp`.

## Notes

The chosen desktop source checks image-buffer allocation before writing a bitmap.
