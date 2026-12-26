# Embedded components library (ECL)

Just a place to keep components/code I re-use.

## Notes

Using:

* [Semantic Versioning 2.0.0](https://semver.org/spec/v2.0.0.html)
* [Conventional Commits 1.0.0](https://www.conventionalcommits.org/en/v1.0.0/)

## Local development environment

You can use the provided devcontainer or setup your own.

```bash
pip install -r requirements.txt
pre-commit install --hook-type commit-msg
```

## Compiling & testing

This project provides CMake presets and workflows to ease building from source code.
A Makefile wraps the common workflows.

List available make targets:

```bash
make help
```

Target | Description
--- | ---
`gcc-unittest` | Run unit tests (GCC, debug)
`clang-unittest` | Run unit tests (Clang, debug)
`gcc-coverage` | Generate a code coverage report (GCC)
`clang-coverage` | Generate a code coverage report (Clang)
`gcc-m7` | Cross-compile for Arm Cortex-M7 (GCC)
`benchmark` | Run benchmarks (GCC, release)
`analyze` | Run clang-tidy, cppcheck, and flawfinder
`format-check` | Check code formatting with clang-format
`clean` | Remove the build directory

List the underlying CMake workflows directly:

```bash
cmake --workflow --list-presets
```
