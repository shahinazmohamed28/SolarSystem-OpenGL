# Solar System (C++ / OpenGL)

A 3D solar system simulation in C++ with OpenGL, GLUT and GLEW. It has planets orbiting the sun, texture mapping, a skybox, camera control and planet selection.

## Files
- `space.cpp`: solar system version with pine trees, night visibility, speed control and all planets.
- `graphics_code.cpp`: version with extra skybox scenes (grass, snow, desert).

Each file has its own `main()`, so build one at a time.

## Requirements
- Windows (uses `windows.h` and `winmm`)
- OpenGL, GLUT (freeglut) and GLEW
- `stb_image.h`
- Texture images (for example `sun.jpg`, `earth.jpg`, skybox images) placed next to the executable. They are not included in this repo.
