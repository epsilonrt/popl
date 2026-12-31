# Contributing to popl

Bug reports, ideas and pull requests are welcome.

## Report a bug or propose an idea

Open an [issue](https://github.com/epsilonrt/popl/issues/new/choose). For a bug, a small program that shows it is the best help. For a security problem, see [SECURITY.md](SECURITY.md) instead.

## Build and test

You need CMake 3.10 or later and a C++11 compiler. From the root of the repository:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
cd build && ctest -C Debug --output-on-failure
```

The warnings are errors. Your pull request is also tested on Linux, macOS and Windows, with GCC, Clang and MSVC.

If you change the README or the comments of the header, also run `.github/scripts/check-readme`, which compiles the examples, and `.github/scripts/build-docs docs`, which needs Doxygen 1.9.8 or later. Any warning is an error.

## Pull requests

Start from `master`, and target `master`. It holds the next version; the published versions are the tags `vX.Y.Z`.

- **One header, C++11, no dependency**: everything stays in `include/popl.hpp`.
- **Compatible**: a program written for an earlier 1.x version must still compile, and behave the same unless it relied on a bug. If your idea needs more than that, open an issue first.
- **Tested**: each fix or new function comes with a test in `test/test_main.cpp` that fails without it.
- **Described**: add a line to `CHANGELOG.md`, under a title `## Unreleased` at the top if the last version is already published.
- **Formatted**: `clang-format` uses the `.clang-format` file of the repository. Only format the lines you change.

## License

Your contributions are published under the [MIT license](https://github.com/epsilonrt/popl/blob/master/LICENSE) of popl.
