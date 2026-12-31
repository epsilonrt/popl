# popl

Program Options Parser Library

[![Release](https://img.shields.io/github/v/release/epsilonrt/popl)](https://github.com/epsilonrt/popl/releases)
[![CI](https://github.com/epsilonrt/popl/actions/workflows/ci.yml/badge.svg?branch=master)](https://github.com/epsilonrt/popl/actions/workflows/ci.yml)
[![Documentation](https://img.shields.io/badge/documentation-online-blue)](https://epsilonrt.github.io/popl/)
[![License](https://img.shields.io/github/license/epsilonrt/popl)](https://github.com/epsilonrt/popl/blob/master/LICENSE)

> This is a maintained fork of [badaix/popl](https://github.com/badaix/popl), written by Johannes Pohl and without changes since 2021. Bug reports and pull requests are [welcome here](CONTRIBUTING.md). If you use the original, see [how to move from 1.3.0](#from-130-to-140).

popl is a C++ command line arguments parser that supports the same set of options as GNU's `getopt` and thus closely follows the POSIX guidelines for the command-line options of a program.

## Features

* Single header file implementation. Simply include and use it!
* No external dependencies, just C++11
* Platform independent
* Supports the same set of options as GNU's `getopt`: short options, long options, non-option arguments, ...
* Supports parsing of `ini` files
* Templatized option parsing: arguments are directly casted into the desired target type
* Automatic creation of a usage message
  * Console help message
  * [Groff](https://www.gnu.org/software/groff/) formatted help message for use in man pages
  * Script snippets for use in [bash completion](https://debian-administration.org/article/316/An_introduction_to_bash_completion_part_1) scripts
* Easy to use: no strange braces syntax, but for each command line option one typesafe object

## Installation

popl is a single file: copy [`include/popl.hpp`](include/popl.hpp) to your project, and include it.

With CMake, you can also use popl as a git submodule:

```bash
git submodule add https://github.com/epsilonrt/popl.git 3rdparty/popl
git -C 3rdparty/popl checkout v1.4.1
```

```cmake
add_subdirectory(3rdparty/popl)
target_link_libraries(my_program PRIVATE popl::popl)
```

or let CMake (3.14 or later) download it:

```cmake
include(FetchContent)
FetchContent_Declare(popl
  GIT_REPOSITORY https://github.com/epsilonrt/popl.git
  GIT_TAG v1.4.1)
FetchContent_MakeAvailable(popl)
target_link_libraries(my_program PRIVATE popl::popl)
```

Since version 1.4.1, popl can also be installed on the system:

```bash
cmake -S . -B build -DPOPL_BUILD_EXAMPLE=OFF -DPOPL_BUILD_TESTS=OFF
sudo cmake --install build
```

and then found by CMake, with the same target `popl::popl`, or by pkg-config, with the name `popl`:

```cmake
find_package(popl 1.4 CONFIG REQUIRED)
target_link_libraries(my_program PRIVATE popl::popl)
```

The packages named `popl` of Linux distributions and of Conan may still be the original, 1.3.0 or earlier.

### From 1.3.0 to 1.4.0

Replace `popl.hpp`: your program compiles without change. Its behaviour changes where 1.3.0 was wrong. Check these points:

* **Values now refused**, with an `invalid_option` exception: a negative number for an unsigned integer, a text that is not a boolean for `Value<bool>`, and `--name=` without a value.
* **8-bit integers**: `Value<uint8_t>` and `Value<int8_t>` read a number, no longer a character.
* **Non-option arguments**: those after `--` are no longer duplicated, and `-` alone is one of them.
* **Ini files**: `switch = false` no longer sets the switch, and the lines without `=` are in `unknown_options()`.
* **Bash completion**: the advanced and expert options are only given on request, with `print(Attribute::expert)`.

The [changelog](CHANGELOG.md) has the full list.

## Howto

Key object is `OptionParser`, which is populated with different option types:

* `Value<T>` Option with argument  
* `Switch` Option without argument  
* `Implicit<T>` Option with optional argument (using an implicit value if no argument is given)  

Next, OptionParser will parse the command line (by passing `argc` and `argv`) and fill the option objects.  
Each option type is initialized with a short option, long option and a help message.  

### Basic usage example

```C++
OptionParser op("Allowed options");
auto help_option   = op.add<Switch>("h", "help", "produce help message");
auto string_option = op.add<Value<std::string>>("s", "string", "some string value");
auto implicit_int  = op.add<Implicit<int>>("m", "implicit", "implicit value", 42);
op.parse(argc, argv);

// print auto-generated help message
if (help_option->is_set())
	cout << op << "\n";
cout << "string_option - is_set: " << string_option->is_set() << ", value: " << string_option->value() << "\n";
cout << "implicit_int  - is_set: " << implicit_int->is_set() << ", value: " << implicit_int->value() << "\n";
```

### Multiple definition

Options can be set multiple times on command line. Use `count()` and `value(n)` to access them:

```C++
cout << "string_option - count: " << string_option->count() << "\n";
if (string_option->is_set())
{
	for (size_t n=0; n<string_option->count(); ++n)
		cout << "string_option #" << n << " - value: " << string_option->value(n) << "\n";
}
```

### Optional arguments

The argument of an `Implicit<T>` option must be joined to it: `-m5` or `--implicit=5`. In `-m 5`, the option takes its implicit value and `5` is a non-option argument, as with `getopt`.

### Integers

Integers are decimal, or hexadecimal with the prefix `0x`. A value that the type cannot hold is refused, such as `-5` for an `unsigned` or `256` for a `uint8_t`.

### Unknown options

By default, they are added to `op.unknown_options()`. With `op.set_strict()`, `parse` throws an `invalid_option` exception that names the wrong option.

### Several calls to parse

The results of the previous calls are kept, for example to read an ini file first, then the command line. Call `op.reset()` to forget them. For a program with commands, `op.parse(argc, argv, 2)` starts after the name of the command.

### Default values

Every option type can have a default value:

```C++
auto string_option = op.add<Value<std::string>>("s", "string", "some string value", "default value");
```

if not set on command line, `string_option->is_set()` will be `false` and `string_option->value()` will be `default value` 
  
### Assigning to a variable

The argument of an option can be directly assigned to a variable:

```C++
std::string s;
/*auto string_option =*/ op.add<Value<std::string>>("s", "string", "some string value", "default value", &s);
```

The variable `s` will carry the same value as `string_option.value()`, and thus the declaration of `string_option` can be omitted.  
  
### Attributes of an option

Options have an `Attribute`: they can be hidden in the auto-created help message, or classified as "advanced", or "expert":

```C++
auto string_option = op.add<Value<std::string>>("s", "string", "some string value");
auto advanced_int  = op.add<Value<int>, Attribute::advanced>("i", "integer", "advanced integer value");
auto hidden_bool   = op.add<Switch, Attribute::hidden>("", "hidden", "hidden flag");
```

Now `cout << op.help()` (same as `cout << op`) will not show the hidden or advanced option, while `cout << op.help(Attribute::advanced)` will show the advanced option. The hidden one is never shown to the user.  
Also an option can be flagged as mandatory by assigning `Attribute::required`

## Example

```C++
#include "popl.hpp"

using namespace std;
using namespace popl;

int main(int argc, char **argv)
{
	float f;
	int m, i;
	bool v;

	OptionParser op("Allowed options");
	auto help_option     = op.add<Switch>("h", "help", "produce help message");
	auto verbose_option  = op.add<Switch>("v", "verbose", "be verbose", &v);
	auto hidden_option   = op.add<Switch, Attribute::hidden>("x", "", "hidden option");
	auto double_option   = op.add<Value<double>>("d", "double", "test for double values", 3.14159265359);
	auto float_option    = op.add<Value<float>>("f", "float", "test for float values", 2.71828182845f, &f);
	                       op.add<Value<int>>("i", "int", "test for int value w/o option", 23, &i);
	auto string_option   = op.add<Value<string>>("s", "string", "test for string values");
	auto implicit_int_option = op.add<Implicit<int>>("m", "implicit", "implicit test", 42);
	auto advanced_option = op.add<Switch, Attribute::advanced>("", "advanced", "advanced option");
	auto expert_option   = op.add<Switch, Attribute::expert>("", "expert", "expert option");
	auto inactive_option = op.add<Switch>("", "inactive", "inactive option");
	inactive_option->set_attribute(Attribute::inactive);
	implicit_int_option->assign_to(&m);

	op.parse(argc, argv);

	// print auto-generated help message
	if (help_option->count() == 1)
		cout << op << "\n";
	else if (help_option->count() == 2)
		cout << op.help(Attribute::advanced) << "\n";
	else if (help_option->count() > 2)
		cout << op.help(Attribute::expert) << "\n";

	// show all non option arguments (those without "-o" or "--option")
	for (const auto& non_option_arg: op.non_option_args())
		cout << "non_option_args: " << non_option_arg << "\n";

	// show unknown options (undefined ones, like "-u" or "--undefined")
	for (const auto& unknown_option: op.unknown_options())
		cout << "unknown_options: " << unknown_option << "\n";

	// print all the configured values
	cout << "verbose_option  - is_set: " << verbose_option->is_set() << ", count: " << verbose_option->count() << ", reference: " << v << "\n";
	cout << "hidden_option   - is_set: " << hidden_option->is_set() << ", count: " << hidden_option->count() << "\n";
	cout << "double_option   - is_set: " << double_option->is_set() << ", count: " << double_option->count() << ", value: " << double_option->value() << "\n";
	cout << "string_option   - is_set: " << string_option->is_set() << ", count: " << string_option->count() << "\n";
	if (string_option->is_set())
	{
	  	for (size_t n=0; n<string_option->count(); ++n)
			cout << "string_option #" << n << " - value: " << string_option->value(n) << "\n";
	}
	cout << "float_option    - is_set: " << float_option->is_set() << ", value: " << float_option->value() << ", reference: " << f << "\n";
	cout << "int w/o option  - reference: " << i << "\n";
	auto int_option = op.get_option<Value<int>>('i');
	cout << "int_option      - is_set: " << int_option->is_set() << ", value: " << int_option->value() << ", reference: " << i << "\n";
	cout << "imp_int_option  - is_set: " << implicit_int_option->is_set() << ", value: " << implicit_int_option->value() << ", reference: " << m << "\n";
	cout << "advanced_option - is_set: " << advanced_option->is_set() << ", count: " << advanced_option->count() << "\n";
	cout << "expert_option   - is_set: " << expert_option->is_set() << ", count: " << expert_option->count() << "\n";
}
```

A call to `popl -s hello -h -m23 test` will produce an output like this:

```shell
Allowed options:
  -h, --help                   produce help message
  -v, --verbose                be verbose
  -d, --double arg (=3.14159)  test for double values
  -f, --float arg (=2.71828)   test for float values
  -i, --int arg (=23)          test for int value w/o option
  -s, --string arg             test for string values
  -m, --implicit [=arg(=42)]   implicit test

non_option_args: test
verbose_option  - is_set: 0, count: 0, reference: 0
hidden_option   - is_set: 0, count: 0
double_option   - is_set: 0, count: 0, value: 3.14159
string_option   - is_set: 1, count: 1
string_option #0 - value: hello
float_option    - is_set: 0, value: 2.71828, reference: 2.71828
int w/o option  - reference: 23
int_option      - is_set: 0, value: 23, reference: 23
imp_int_option  - is_set: 1, value: 23, reference: 23
advanced_option - is_set: 0, count: 0
expert_option   - is_set: 0, count: 0
```
