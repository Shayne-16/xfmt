# XFMT - A Type-Safe String Formatting Library

(**note**:This file translate by DeepSeek,Chinese version is [here](README_zh.md) )

xfmt is a simple, lightweight, zero-dependency string formatting library written using the C11 standard.

The library provides a `"{}"`-style placeholder to implement formatted output for strings. It currently supports formatted output for the C types `int`, `unsigned int`, `double/float`, `char*/const char*`, and basic pointers. (It supports binary, octal, and hexadecimal output for integers.)

## Features

1. Automatically infers the parameter type corresponding to `{}` (`{d}`, `{u}`, `{f}`, `{s}`, `{b}`, `{o}`, `{x}`, `{X}`, `{p}`).
2. Supports width and precision formatting for integers and floating-point numbers (e.g., `{d:5}` -> `00042`, `{f:.3}` -> `3.14`).
3. Outputs `"?"` for incorrect type matches.
4. Supports outputting the same parameter in different formats by specifying an index.
5. Uses `{{` and `}}` to output the literal characters `"{"` and `"}"`.

## Directory Structure

    xfmt/
    ├── include/ # Public headers
    ├── src/ # Implementation
    ├── test/ # Unit tests (include example.c file)
    ├── xmake.lua # Build script
    └── README.md

## Module Description

    xmem -> lightweight malloc wrapper
    xstr -> an SDS-style dynamic string library
    xfmt -> the core of the formatting engine library, implemented using an FSM

## How to Build

Run the following commands directly in the terminal (make sure `xmake` is installed on your system!):

```
xmake
xmake run test_xfmt
xmake run xfmt-example
xmake install
```

These commands will build the xfmt library, run the test cases and example code, and finally install xfmt to your system.

If the build succeeds, you should be able to directly see the output of the test cases and `example.c`.

## How to Use

### Quick Start

```c
#include "xfmt.h"
#include "xstr.h"

#include <stdio.h>
#include <stddef.h>
int main()
{
    int num = 10; 
    FmtData args[]={
        ANYTYPE(42),    //This macro will auto generate FmtData type object
        ANYTYPE(3.1415926),
        ANYTYPE((void*)&num)
    };

    xstr s = xstr_create();
    if(s == NULL) return -1;

    size_t buf_len = xformat(&s,"42 = {d}, PI = {f:3.2}, ptr(num) = {p}",args,3);

    if(buf_len == ((size_t)-1))
    {
        xstr_free(s);
        return 1;
    }
    printf("s = %s\n",s);

    xstr_clean(s);

    xformat(&s,"{0d} = {0x} = {0b}",args,1);
    printf("s = %s\n",s);

    xstr_free(s);
    return 0;
}
```

PS: A minimal usage example of xfmt is provided in `test/example.c`.

The xfmt library provides a core function `xformat(buf, fmt, args, cnt)`. You need to provide `xformat` with an `xstr`-type buffer object `buf` (note: if you need to use the `char*` type, please manually create an `xstr` object using `xstr_new()`!), a specified format pattern string `fmt`, an `FmtData*` data object, and the corresponding number of objects. When `xformat()` executes successfully, it returns the length of the formatted string and outputs the formatted string to `buf`; otherwise, it returns `(size_t)-1` to indicate an error.

### Formatting Modes

xfmt uses a Python-like formatting scheme. In the format string, `{}` is used as a placeholder, and `xformat` automatically matches and fills in the appropriate parameters. At the same time, if you need to specify the type of the placeholder, you can put the corresponding data identifier character inside `{}` to specify the output data format. (Note! This may trigger xfmt's type checking mechanism. Please ensure that the parameters you provide can be parsed by the corresponding format mode!)

Currently supported format characters are:

> `{d}` -> signed integer output
> `{u}` -> unsigned integer output
> `{f}` -> floating-point output
> `{b}`, `{o}`, `{x}`, `{X}` -> output integers in binary, octal, and hexadecimal (case-sensitive) formats respectively
> `{s}` -> string output
> `{p}` -> output the address corresponding to the parameter

In addition, for `d`, `u`, and `f`, xfmt supports controlled output of width and precision.

For example, for the integer `42`, if you want to right-align it to `x` digits, you can specify it with `{d:x}` (currently only `0` padding is used; custom character padding may be considered in the future), and for the floating-point number `3.1415926`, you can use `{f:.2}` to limit the output to `3.14`.

If you need to format certain parameters multiple times in different ways, xfmt provides an indexing mechanism to specify the parameter object to format. Its syntax is `{idx type}`.

For example, for an integer parameter `42`, if we want to output its binary, octal, and hexadecimal forms respectively, we can use `"num = {0b} = {0o} = {0x}"` for diversified output (indexes start from 0 by default).

## License

The xfmt library uses the [MIT License](LICENSE). This means you are free to copy, modify, merge, publish, and even use the code in xfmt commercially. You only need to ensure that the copyright notice is fully retained; no additional authorization from the copyright owner is required.

For details about the license, please refer to the LICENSE file.

## Afterword

This is my first time releasing an open-source project. Please forgive my shortcomings, and thank you for your understanding! QwQ

This is my first time uploading an open-source project.
Sorry for any inconvenience, and thanks for your understanding! QwQ
