# XFMT - Type-safe string formatting written by c11 

xfmt is a lightweight,zero-dependency c11 library for type-safe string formatting. \

It provides "{}" styles,width/precision control,indexing and base conversions(binary,octal and hex). \

## Feature

>   Auto‑type placeholder `{}`
>   Explicit types: `{d}`, `{u}`, `{f}`, `{s}`, `{b}`, `{o}`, `{x}`, `{X}`
>   Width control (zero padding) – `{d:5}` → `00042`
>   Precision control (floating point) – `{f:.2}` → `3.14`
>   Combined width & precision – `{f:8.3}` → `   3.142`
>   Index placeholders for reusing arguments – `{0d} {1f:.2}`
>   Type safety – mismatch outputs `?`
>   Escape `{{` and `}}`
>   Multi‑digit index support – `{10d}`

## Directory Structure
    xfmt/
    ├── include/ # Public headers
    ├── src/ # Implementation
    ├── test/ # Unit tests
    ├── xmake.lua # Build script
    └── README.md

## How-to-build

You can just input xmake for compiling,and it will output test result(see test/test.c)

    ```bash
    xmake
    xmake run test_xfmt
    xmake install
    ```

## How-to-use
   ### Quick Start

   ```c
    #include "xfmt.h"
    #include "xstr.h"

    int main() {
        xstr s = xstr_create();
        FmtData args[] = {
            ANYTYPE(42),
            ANYTYPE(3.14) //This macro will auto generate FmtData type object
        };
        xformat(s, "{0d} {1f:.2}", args, 2);
        printf("%s\n", s);  // Output: "42 3.14"
        xstr_free(s);
        return 0;
    }
   ```

## Modules
    xmem -> Lightweight malloc wrapper

    tool -> Promote some tools for other modules

    xstr -> Dynamic string(sds-style like)

    xfmt -> Formatting engine

## License

    MIT License(see LICENSE for details)

**Note:**
>This is my first time uploading an open-source project. \
>Sorry for any inconvenience, and thanks for your understanding! \
>QwQ
