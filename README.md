# MiniMLIR

A minimal MLIR implementation for educational purposes.

## Overview

MiniMLIR is a simplified implementation of the core concepts behind LLVM's MLIR (Multi-Level Intermediate Representation). It is designed for learning and understanding the fundamental design patterns of modern compiler infrastructure.

## Features

- **SSA-based IR**: Full support for Static Single Assignment form
- **Multi-level Dialects**: Pluggable dialect system similar to MLIR
- **Type System**: Extensible type system with uniquing
- **Attribute System**: Flexible attribute system
- **Pass Infrastructure**: Modern pass manager design
- **Pattern Rewriting**: Pattern-based IR transformation

## Requirements

- CMake 3.20+
- C++20 compiler (GCC 11+, Clang 14+, or MSVC 19.30+)
- GoogleTest (automatically fetched if not found)

## Building

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

### Build Options

| Option | Default | Description |
|--------|---------|-------------|
| `MINI_MLIR_ENABLE_TESTS` | ON | Enable unit tests |
| `MINI_MLIR_ENABLE_EXAMPLES` | ON | Build examples |
| `MINI_MLIR_ENABLE_DOCS` | OFF | Build documentation |
| `MINI_MLIR_ENABLE_ASAN` | OFF | Enable AddressSanitizer |
| `MINI_MLIR_WERROR` | OFF | Treat warnings as errors |

## Running Tests

```bash
# Unit tests
cmake --build . --target check

# Or using CTest directly
ctest --output-on-failure
```

## Project Structure

```
mini-mlir/
├── include/mini_mlir/    # Public headers
│   └── Support/          # Support library
├── lib/                  # Implementation files
├── tools/                # Command-line tools
├── unittests/            # Unit tests
├── test/                 # Integration tests (lit)
├── docs/                 # Documentation
└── examples/             # Example programs
```

## Documentation

See [docs/design.md](docs/design.md) for the overall design document.

## License

MIT License
