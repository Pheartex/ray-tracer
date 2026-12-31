# Ray Tracer

A ray tracer written from scratch in C17. It uses only the standard C library and OpenMP: the image writer, OBJ reader, random number generator and acceleration tree are all in this repository.

![Cistern: arched columns in water with a glass sphere](gorseller/asama-13-sarnic.png)

- **Light:** path tracing with indirect lighting, shadows, reflections and glass
- **Geometry:** spheres, infinite planes, triangles, OBJ models and surfaces made from formulas
- **Speed:** a bounding volume hierarchy (BVH) and up to 4 threads
- **Repeatable:** the image is the same byte for byte, whatever the thread count and even after an interruption

| Domino | Cappadocia |
|---|---|
| ![A spiral of coloured dominoes frozen as it falls](gorseller/asama-13-domino.png) | ![Rock towers and balloons by a lake](gorseller/asama-13.png) |

## Build and run

You need Windows and MinGW-w64 gcc (tested with 14.2). The compiler path is on the `MINGW` line in `build.bat`; change it if yours is somewhere else. Run these in PowerShell, in the project folder.

| Command | What it does |
|---|---|
| `.\build.bat` | Builds `build\isin.exe` |
| `.\build.bat ciz` | Draws the test scene at 320x180: `build\cikti.bmp` |
| `.\build.bat final sarnic` | Draws a scene in full quality (1920x1080, 256 samples per pixel). `domino` and `kapadokya` also work |
| `.\build.bat test` | Builds and runs all tests |
| `.\build.bat olcum` | Measures the BVH |

To see the scenes in the browser, run `SITE-BASLAT.bat` (needs Node.js).

## Measurements

Intel Core i7-13650HX, Windows 11, gcc 14.2, `-O2`.

**BVH**, 160x90, 1 sample per pixel, one thread:

| Triangles | Without the tree | With the tree | Times faster | Different pixels |
|---:|---:|---:|---:|---:|
| 240 | 78 ms | 4.2 ms | 18 | 0 |
| 3,840 | 1,716 ms | 6.5 ms | 264 | 0 |
| 61,440 | 27,076 ms | 8.6 ms | 3,159 | 0 |

**Threads**, 320x180, 64 samples, 61,440 triangles:

| Threads | Time | Speed-up |
|---:|---:|---:|
| 1 | 1.867 s | 1.00 |
| 2 | 0.934 s | 2.01 |
| 4 | 0.536 s | 3.46 |

## Design decisions

- **The random seed is the pixel number.** The result doesn't depend on which thread draws which pixel ([cizim.c](src/cizim.c))
- **No locks and no data races.** Threads only read the scene, and each one writes only to its own row
- **The triangle test looks at the signs of the edges.** Two neighbouring triangles can't disagree about their shared edge, so rays don't slip between them ([ucgen.c](src/ucgen.c))
- **Interrupted renders continue.** Every finished row is saved with a checksum. The program was killed 25 times at random moments, and the image matched an uninterrupted render byte for byte ([kayit.c](src/kayit.c))

The [Turkish README](README.tr.md) has the full story: every stage with its image, all measurements and the papers behind the methods. Names and comments in the code are in Turkish.
