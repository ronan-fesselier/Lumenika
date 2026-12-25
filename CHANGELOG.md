# Changelog

## [Unreleased]

### Added

#### Gfx

##### buffers

- `VertexLayout`: descriptor for vertex attribute formats and stride/offset metadata

##### shaders

- `Uniforms`: typed helper aliases for scalar/vector/matrix uniform values, plus `Uniform` variant over all supported types

#### OpenGL

- `lumenika::gl` CMake target, static by default or shared with `BUILD_SHARED_LIBS=ON`

- Platform support: Linux (GLX) and Windows (WGL)
- Khronos extension headers fetched during CMake configuration on Windows when missing

##### core

- `Functions`: custom OpenGL function loader and typed wrappers for OpenGL 1.0-4.6
- `Context`: thread-local class with GL function table initialization in `initialize()`
- `Buffer`: RAII wrapper for OpenGL buffer objects (bind/upload/subrange/indexed binding)
- `Texture2D`: RAII wrapper for 2D texture allocation/upload and sampling parameters
- `ShaderProgram`: RAII wrapper for shader compile/link/bind and uniform updates
- `VertexArray`: RAII wrapper for OpenGL vertex array objects

#### Tests

- `gfx/buffers/tests_VertexLayout`: validates component count/size/integer classification and attribute offset packing

- `gl/core/tests_Functions`: verifies GL binding mappings and wrapper-to-pointer consistency
- `gl/core/tests_Texture2D`: validates format rejection and allocate guard conditions
- `gl/core/tests_ShaderProgram`: validates pipeline validation rules and file-loading error paths

#### Samples

- `lumenika::samples::common` shared library: sample framework with X11/GLX and Win32/WGL backends

- `basic/hello-triangle`: colored triangle demo

### Changed

- NIL

### Deprecated

- NIL

### Removed

- NIL

### Fixed

- NIL

### Security

- NIL
