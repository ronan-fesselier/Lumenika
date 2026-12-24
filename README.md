# Lumenika

[![GitHub](https://img.shields.io/github/license/ronan-fesselier/lumenika?style=flat-square)](LICENSE)

A lightweight, C++20 OpenGL graphics library.

## Installation

### Prerequisites

- **CMake** 3.25 or later
- **C++20 compiler**

### Build from Source

#### CMake options

| Option                        | Default | Description                       |
| ----------------------------- | ------- | --------------------------------- |
| `LUMENIKA_WARNINGS`           | `OFF`   | Enable strict compiler warnings   |
| `LUMENIKA_WARNINGS_AS_ERRORS` | `OFF`   | Treat compiler warnings as errors |

```bash
git clone https://github.com/ronan-fesselier/lumenika.git
cd lumenika

cmake -B build -S .
cmake --build build
```

## Changelog

See [CHANGELOG.md](CHANGELOG.md) for a history of changes to this project.

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
