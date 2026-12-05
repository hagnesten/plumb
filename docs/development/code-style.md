# Code style

These rules apply to every source file. The build does not enforce all of them, so check them in review.

## Files and folders

- Every `.cpp` has a `.h` with the same name, and both live in a folder named after them: `src/inspect/entropy/entropy.cpp` and `src/inspect/entropy/entropy.h`. A header may stand alone when it only declares types, such as `src/script/tree/tree.h`.
- A folder holds either files or folders, never both. When a component grows, split it into job-named subfolders (`decompiler/lift/x86`, `decompiler/emit/expressions`) rather than adding files beside existing ones.
- Every source file is listed by name in `plumb.vcxproj` and `plumb.vcxproj.filters`, and every `.cpp` in the `Makefile`. No wildcards. A filter exists for each folder.
- The `Makefile` uses LF line endings.

## What goes where

- Every `struct`, `class` and `enum` is defined in a header, never in a `.cpp`.
- Tables of data are defined in the `.cpp` and declared `extern` in the header, with their size as a `constexpr` next to them.
- General helpers (text, bytes, sorting, clocks, files) belong in `src/base`, so they are written once. Feature code does not keep private copies of them.
- Platform calls go through `src/platform`. Feature code does not include `windows.h` or call Linux syscalls directly.
- Code that exists only for tests and headless tools is wrapped in `#ifdef PLUMB_HARNESS`. Windows Debug builds and every Linux build define it; Windows Release does not, so that code is compiled out of the shipped executable.

## Namespaces and definitions

There are no `namespace` blocks in `.cpp` files. Functions are defined with their qualified names:

```cpp
double inspect::shannon ( const uint8_t* data, uint64_t size ) {

	if ( !size )
		return 0.0;

	uint64_t counts [ 256 ] = { };

	for ( uint64_t i = 0; i < size; i++ )
		counts [ data [ i ] ]++;

	...

}
```

Headers declare everything inside one `namespace` block named after the top-level folder.

## Formatting

- Tabs for indentation.
- One space inside every pair of parentheses, brackets and template angle brackets: `call ( a, b )`, `items [ i ]`, `static_cast < int32_t > ( value )`, `base::list < uint8_t >`.
- A blank line after the opening brace of a function or block that holds more than one statement, and before its closing brace.
- A blank line between a group of declarations and the statements that follow, and around each control block.
- Single-statement bodies go on the next line without braces. Braces are used when either branch of an `if`/`else` needs them.
- Lines are not wrapped by length.

## Names

- `snake_case` for functions, variables, types and files.
- `UPPER_CASE` for enumerators.
- Names say what something is, in full words: `section_name`, not `sn` or `get_sec_nm`.
- Booleans read as a statement: `ready`, `has_version`, `is_unsigned`.

## Types and the runtime

- Fixed-width integers from `base/types`: `int32_t`, `uint64_t`, and so on.
- No C runtime and no standard library. Containers, text and formatting come from `src/base` (`base::list`, `base::text`, `base::writer`). The executable has its own entry point and allocator in `src/runtime`.
- No third-party code, including Microsoft helper libraries. File formats, decoders, parsers and the renderer are written here.
- Casts are explicit `static_cast`, `reinterpret_cast` or `const_cast`. No C-style casts.

## Comments

There are none. Names and structure carry the meaning. When code needs explaining, rename or split it.

## Interface headers

Every `src/ui` translation unit force-includes a precompiled header containing `windows.h`. Headers used by the UI must not use identifiers that `windows.h` defines as macros, such as `IN`, `OUT`, `CONST`, `DELETE` or `ERROR`.

## Commits

One short line saying what changed, in the imperative: `Add the Binary info view for PE, ELF and Mach-O`. No trailers. Commit each finished piece on its own rather than in large batches.
