# SIEVE

> Filter before you commit.

SIEVE is an extensible, local-first Git repository
security scanner developed in C++.

## Planned Features

- Secret and credential detection
- Sensitive configuration file detection
- Git staged file scanning
- Pre-commit security protection
- Security report generation
- Modular object-oriented scanning engine

## Tech Stack

- C++17
- CMake
- Git
- Qt 6 (planned)

## Build

```bash
cmake -S . -B build
cmake --build build
./build/sieve
```

## Development Status

Currently under development.
