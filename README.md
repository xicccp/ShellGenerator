# ShellGenerator

An interactive 3D procedural seashell generator built with **C++17**, **Qt 6**, and **OpenGL 3.3 Core**.

## What It's Based On

The geometry follows **David M. Raup's (1966) mathematical model of shell coiling** (*Geometric Analysis of Shell Coiling: General Problems*, *Journal of Paleontology*, 40(5), 1178–1190). Rather than sculpting meshes by hand, Raup's morphospace describes a logarithmic helicospiral swept backward from the aperture ($u = 0$) using four dimensionless parameters:

- **`W` (Whorl Expansion Rate):** how much the generating curve scales per full revolution ($s(u) = W^u$). Exposed on a **logarithmic slider** (`1.12` to `100,000`) so both tightly coiled gastropods and high-$W$ bivalves are reachable.
- **`D` (Distance from Coiling Axis):** ratio of inner to outer margin radius ($r_{\text{in}} / r_{\text{out}} \in [0.00, 0.85]$), controlling how tightly the whorls wrap around the axis.
- **`T` (Whorl Translation Rate):** axial displacement along the coiling axis ($z_c(u) = r_c(0)\,T\,(s(u) - 1)$). Supports dextral ($T > 0$), planispiral ($T = 0$), and sinistral ($T < 0$) shells.
- **`S` (Aperture Shape):** aspect ratio ($b/a$) of the elliptical generating curve, ranging from flattened abalone/bivalve profiles to tall narrow *Conus* apertures.

Each generated mesh is normalized to a constant bounding box size and centered at the origin so changing `W`, `D`, `T`, or `S` modifies only the **shape**, never the on-screen scale.

## Features

- **Real-time Raup morphospace exploration** with sliders for `W` (log), `D`, `T`, and `S`.
- **Paired bivalve mode** (`Bivalve (2 valves)`): mirrors a second symmetric valve across the aperture plane with reversed winding and a slight hinge gape so the interior stays visible.
- **8 built-in presets:** `Nautilus`, `Ammonite`, `Snail`, `Turritella`, `Conus`, `Abalone`, `Bivalve`, and `Spirula`.
- **Two-sided textured rendering:**
  - Smooth UV mapping with welded seam normals (`v = 0 / 2π`).
  - Distinct **exterior** (satin banded shell texture) and **interior** (smooth, slightly iridescent mother-of-pearl/nacre) materials using `gl_FrontFacing`.
  - Linear-space lighting with hemisphere ambient, 3-point lights (key, fill, back/rim), Fresnel rim highlight, Reinhard tone mapping, and sRGB gamma correction.
- **Custom background and textures:** ships with bundled assets in `assets/` and provides buttons (`Background...`, `Exterior Tex...`, `Interior Tex...`, `Reset`) to swap images at runtime. Aspect-ratio-preserving *cover* scaling keeps the background undistorted on resize.
- **Interactive 3-axis view:** unconstrained quaternion rotation (left-drag to rotate freely on X/Y including upside down, right-drag or `Shift` + drag to roll, scroll wheel to zoom, double-click or buttons to flip/turn/roll/reset).

## Requirements

- CMake 3.21+
- C++17 compiler
- Qt 6 (`Widgets`, `OpenGL`, `OpenGLWidgets`)
- OpenGL 3.3 Core-capable driver

## Build & Run

The easiest way is using the included wrapper script, which configures, builds (using all CPU cores), and launches the app automatically:

```bash
./run.sh
```

Useful options:

```bash
./run.sh --rebuild     # Clean build/ and rebuild from scratch
./run.sh --build-only  # Build without launching
```

It also automatically cleans conflicting VS Code Snap GTK/GSettings environment variables when run from VS Code's integrated terminal.

If you prefer running CMake manually:

```bash
cmake -B build
cmake --build build
./build/ShellGenerator
```

CMake automatically copies the GLSL shaders (`shaders/`) and default PNG images (`assets/`) into `build/` when building or whenever those files change.

## Project Structure

```text
ShellGenerator/
├── CMakeLists.txt
├── assets/          # Default background, exterior, and nacre interior textures
├── include/         # MainWindow, Renderer, and ShellModel headers
├── shaders/         # GLSL 330 core shaders for the shell and background
└── src/             # Application entry point, UI, OpenGL renderer, and Raup generator
```
