# Changes

## 1.4.1

Only the comments and the version number of `popl.hpp` change since 1.4.0.

### Added

- The installed copy is found by `find_package(popl CONFIG)`, with the target `popl::popl`, and by pkg-config.
- [Documentation](https://epsilonrt.github.io/popl/) of all the public functions.

## 1.4.0

First version of the fork of [epsilonrt](https://github.com/epsilonrt/popl). The programs written for 1.3.0 still compile; their behaviour changes where 1.3.0 was wrong.

### Fixed

- The arguments after `--` were parsed twice: they were duplicated, and `-- -1` also set the option `-1`.
- `-` alone was lost. It is now a non-option argument.
- `--name=` took the next argument as its value. It is now a missing argument.
- `--=5` set the first option without a long name.
- A negative number was accepted, and changed, for an unsigned integer.
- `Value<uint8_t>` and `Value<int8_t>` read and displayed a character instead of a number.
- `Value<bool>` read any unknown text, or no text at all, as `false`. It accepts `1`, `true`, `yes`, `on`, `0`, `false`, `no` and `off`; anything else is refused.
- The numbers depended on the locale of the program: `19,200` could be displayed or accepted.
- A number followed by a space was refused.
- In an ini file, `switch = false` set the switch.
- In an ini file, the lines without `=` were ignored. They are now in `unknown_options()`.
- Undefined behaviour with the non-ASCII characters of an ini file.
- The hidden options changed the layout of the help message.
- `BashCompletionOptionPrinter::print` ignored its argument: the advanced and expert options are now only given on request.
- `GroffOptionPrinter` did not escape the special characters of groff.
- The project did not build with CMake 4, nor its tests with a recent glibc.

### Added

- Hexadecimal integers, with the prefix `0x`.
- `OptionParser::set_strict()`: refuse the unknown options, with the error `unknown_option`.
- `OptionParser::is_set()`, from a proposal of [badaix/popl#20](https://github.com/badaix/popl/pull/20).
- `start_index` argument of `OptionParser::parse`, from [badaix/popl#19](https://github.com/badaix/popl/pull/19).
- Parsing an ini file returns `false` if the file cannot be read.
- CMake target `popl::popl`. The example and the tests are only built when popl is the main project.
