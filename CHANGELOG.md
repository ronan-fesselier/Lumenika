# Changelog

## [Unreleased]

### Added

#### OpenGL

- `lumenika::gl` CMake target, static by default or shared with `BUILD_SHARED_LIBS=ON`

- Platform support: Linux (GLX) and Windows (WGL)
- Khronos extension headers fetched during CMake configuration on Windows when missing

##### core

- `Functions`: custom OpenGL function loader and typed wrappers for OpenGL 1.0-4.6
- `Context`: thread-local class with GL function table initialization in `initialize()`

#### Tests

- `gl/core/tests_Functions`: verifies GL binding mappings and wrapper-to-pointer consistency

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
