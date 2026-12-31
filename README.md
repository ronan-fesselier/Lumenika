# Lumenika

[![GitHub](https://img.shields.io/github/license/ronan-fesselier/lumenika?style=flat-square)](LICENSE)
[![Build and Test](https://img.shields.io/github/actions/workflow/status/ronan-fesselier/lumenika/build-and-test.yml?branch=main&label=build%20and%20test&style=flat-square)](https://github.com/ronan-fesselier/lumenika/actions/workflows/build-and-test.yml)
[![CodeQL](https://img.shields.io/github/actions/workflow/status/ronan-fesselier/lumenika/codeql.yml?branch=main&label=codeql&style=flat-square)](https://github.com/ronan-fesselier/lumenika/actions/workflows/codeql.yml)

A lightweight C++20 OpenGL wrapper for Linux/X11 (GLX) and Windows (WGL).
It exposes the OpenGL 1.0-4.6 API through a typed C++ interface, with no runtime dependencies beyond the system OpenGL and windowing libraries.

## Installation

### Prerequisites

- **CMake** 3.25 or later
- **C++20 compiler**
- **OpenGL** driver (Linux/X11 or Windows/WGL). The function table loads whichever version is actually available, from 1.0 up to 4.6

### Build from Source

#### CMake options

| Option                        | Default | Description                       |
| ----------------------------- | ------- | --------------------------------- |
| `LUMENIKA_BUILD_TESTS`        | `OFF`   | Build unit tests                  |
| `LUMENIKA_BUILD_SAMPLES`      | `OFF`   | Build sample executables          |
| `LUMENIKA_WARNINGS`           | `OFF`   | Enable strict compiler warnings   |
| `LUMENIKA_WARNINGS_AS_ERRORS` | `OFF`   | Treat compiler warnings as errors |

Example - build everything in debug:

```bash
git clone https://github.com/ronan-fesselier/lumenika.git
cd lumenika

cmake -B build -S . -DCMAKE_BUILD_TYPE=Debug -DLUMENIKA_BUILD_TESTS=ON -DLUMENIKA_BUILD_SAMPLES=ON
cmake --build build
```

### Running Tests

```bash
cmake -B build -S . -DLUMENIKA_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build
```

## Public API entry points

- `include/lumenika/Lumenika.h` (umbrella header)
- `include/lumenika/gfx/Gfx.h` (higher-level graphics helpers)
- `include/lumenika/gl/Gl.h` (core OpenGL API)
- `include/lumenika/math/Math.h` (vector, matrix and quaternion math helpers)
- `include/lumenika/scene/Scene.h` (camera and light descriptors)

## Project Structure

```text
lumenika/
├── include/lumenika/
│   ├── Lumenika.h                # Public umbrella header
│   ├── gfx/
│   │   ├── Gfx.h                 # Higher-level graphics API entry point
│   │   ├── buffers/              # Vertex layout descriptors
│   │   ├── mesh/                 # CPU-side mesh data and primitive generators (cube, sphere, plane, quad)
│   │   ├── pipeline/             # Render state/mode descriptors, draw command queue, shared binding conventions
│   │   ├── resources/            # Typed opaque handles and generic resource cache
│   │   └── shaders/              # Uniform helpers
│   ├── gl/
│   │   ├── Gl.h                  # Core OpenGL API entry point
│   │   ├── core/
│   │   │   ├── buffers/          # Buffer objects (VBO/SSBO/UBO wrappers)
│   │   │   ├── functions/        # Per-version function classes (Functions_1_0.h-Functions_4_6.h)
│   │   │   ├── shaders/          # Shader program wrapper
│   │   │   ├── textures/         # Sampler and texture wrappers
│   │   │   ├── Context.h         # Per-thread GL function table initialization
│   │   │   ├── Functions.h       # Full OpenGL 1.0-4.6 C++ wrapper
│   │   │   ├── GlDefinitions.h   # All GL constants
│   │   │   └── GlTypes.h         # Core GL type aliases (GLuint, GLfloat, etc.), GLsync and GLDEBUGPROC
│   │   ├── material/             # High-level material (shader, render state, uniform/texture bindings), BlinnPhongMaterial/UnlitMaterial facades, ShaderFeature permutations
│   │   ├── mesh/                 # GPU-side mesh wrapper (VAO/VBO/EBO setup, instance attribute streams)
│   │   ├── resources/            # Handle-keyed caches for GL resources (samplers, meshes, shaders, textures, materials)
│   │   └── pipeline/             # Framebuffer/render target wrapper, RenderState application, RenderResources bundle, RenderPass/GeometryPass/PresentPass/PostProcessPass/SkyboxPass/GridPass/AxesPass/TransparentPass/WboitPass/DirectionalShadowPass/SpotShadowPass/PointShadowPass, Renderer/FrameData
│   ├── math/
│   │   ├── Math.h                # Math umbrella header
│   │   ├── Mat3.h                # 3x3 matrix helpers and inverse-transpose normal matrix
│   │   ├── Mat4.h                # 4x4 matrix transforms, projection, view, multiplication
│   │   ├── Quat.h                # Quaternion type and rotation helpers
│   │   └── Vec3.h                # 3D vector arithmetic helpers
│   └── scene/
│       ├── Scene.h               # Scene umbrella header
│       ├── cameras/              # Camera and orbit camera controller
│       └── lights/               # Light descriptors
├── resources/
│   └── glsl/                     # GLSL sources embedded into lumenika-gl (lmnk::gl::shaders registry)
├── samples/
│   ├── app/                      # Shared sample framework (X11/GLX and Win32/WGL window + context setup)
│   ├── basic/                    # Focused single-feature samples (textures, normal maps, model import, shadows)
│   └── direct-rendering/         # Samples composing multiple RenderPass stages (overlays, transparency, shadow passes)
├── src/                          # Implementation
├── tools/
│   └── embedded-resource/        # EmbeddedResource.h and the lumenika-resourcegen CLI tool
└── tests/                        # Unit tests
```

## Changelog

See [CHANGELOG.md](CHANGELOG.md) for a history of changes to this project.

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Third-party sample dependencies

- [stb_image](https://github.com/nothings/stb) by Sean Barrett and contributors (MIT)
- [LearnOpenGL](https://github.com/JoeyDeVries/LearnOpenGL) resources by Joey de Vries (MIT)

## Development dependencies licenses

- **[doctest](https://github.com/doctest/doctest)**: Testing framework (MIT License) - Development only
