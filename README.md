# Evergreen

Example code for a single test scenario of

> **SchurVBD: Accelerating Vertex Block Descent by Mitigating Pseudo-Stiffness via Local Schur Relaxation**
> Yuxiong Qin, Yukun Zhou, Qingfu Zhang, Zhongkai Zhang
>
> [https://dl.acm.org/doi/10.1145/3872759](https://dl.acm.org/doi/10.1145/3872759)

![Teaser](teaser.png)

A thin elastic plate is dropped onto two fixed cylinders. The prototype implements the solver on top of a standard VBD Gauss-Seidel step: an offline local Schur complement of the rest-shape connectivity prior, an online additive correction that reuses the force and Hessian already assembled by VBD, and the active contact fallback. A small OpenGL viewer displays the result.

![Thin plate scene](thin_plate.png)


## Build

- CMake 3.15+
- CUDA Toolkit 12.x, GPU of compute capability 8.0 or higher
- Visual Studio 2022 (MSVC)

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

## Run

```
build/bin/Release/Evergreen.exe
```

Press `Space` to start or pause the simulation.

## Layout

| Path | Contents |
| --- | --- |
| `src/solver/` | VBD step and the SchurVBD additive correction |
| `src/utils/` | Offline precomputation of the local Schur complement |
| `src/scene/`, `src/basic/`, `src/rendering/` | Scene setup and OpenGL viewer |
| `resource/` | Tetrahedral mesh of the plate |

`external/` bundles GLFW, GLAD and GLM.
