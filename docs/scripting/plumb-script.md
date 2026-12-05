# Plumb Script

Plumb Script (`.psc`) is Plumb's own scripting language. It reads like C or JavaScript, works on 64-bit integers, text and lists, and calls the [API](api.md) directly by name.

```c
#include <stdio.h>
#define LIMIT 10

const char *describe(uint64_t address) {
    return format("%s at %s", name(address), hex(address));
}

int main(void) {
    var all = functions();

    for (int i = 0; i < LIMIT && i < len(all); i++)
        printf("%s\n", describe(all[i]));

    return 0;
}
```

## Program structure

- Statements at the top level run first, in order. Then `main()` runs if the script defines it.
- Functions are defined at the top level, either C style (`int add(int a, int b) { ... }`) or with `func add(a, b) { ... }`. A prototype ending in `;` is accepted and ignored. Missing arguments are `none`, and a function without `return` gives `none`. Calls may nest 200 deep.
- Variables are declared with a C type or with `var`. Top-level variables are global; the rest last until the end of their block. Assigning to a name that was never declared is an error caught before the script runs.
- Control flow: `if`/`else`, `while`, `do`/`while`, `for (init; test; step)`, `switch`/`case`/`default`, `break`, `continue`, `return`. A `return` at the top level ends the script.
- Comments are `//` and `/* */`.

## Coming from C or JavaScript

Plumb Script is not a C compiler and not a JavaScript engine. It accepts the common habits of both, so code written either way runs with few or no changes.

| JavaScript | Plumb Script |
| --- | --- |
| `let x = 1;`, `const y = 2;` | Declare variables, the same as `var`. |
| `function add(a, b) { ... }` | Defines a function, the same as `func`. |
| `===`, `!==` | Mean `==` and `!=`. Comparison already checks types: a number never equals text. |
| `console.log(a, b)` | Prints the values separated by spaces, the same as `print`. `console.info`, `console.warn` and `console.error` do the same. |
| `[1, 2, 3]`, `list[i]`, `list.length` | Lists and indexing work. Use `len(list)` for the length. |

Typing a line after `psc` in the output pane's command line works like a browser console: the value of the last expression is shown when the line finishes, such as `= 1951 (0x79F)` for `psc len(functions())`. Lines that end in an output call or an assignment show nothing extra.

## Writing C

Plumb Script accepts the parts of C that matter for scripting, so most small C programs run unchanged.

| C feature | In Plumb Script |
| --- | --- |
| Declarations | `int`, `char`, `short`, `long`, `unsigned`, `signed`, `const`, `bool`, `float`, `double`, `void`, `size_t`, `intptr_t`, `int8_t` to `uint64_t`, and the Windows names `BYTE`, `WORD`, `DWORD`, `QWORD`, `BOOL`, `UINT`, `LONG`, `ULONG`, `LONGLONG`, `ULONGLONG`, plus `ea_t`. Pointer stars are accepted. |
| Arrays | `int a[16];` makes a list of 16 zeros. `int b[] = { 1, 2, 3 };` and `char s[] = "text";` initialize from the right-hand side. |
| Casts | `(uint8_t)x`, `(short)x` and the other integer casts truncate and sign-extend exactly as C does. `(bool)x` gives 0 or 1. Pointer casts and 64-bit casts leave the value as it is. |
| `sizeof` | `sizeof(type)` for the type names above, with pointers 8 bytes and `long` 8 bytes (LP64). |
| Literals | Decimal, `0x` hex, `0b` binary, `'A'` character constants, and the suffixes `u`, `l`, `ul`, `ll`, `ull`. |
| `NULL` | 0. |
| Preprocessor | `#include <...>` is ignored, `#include "file.psc"` includes another script, `#define NAME value` substitutes tokens. `#pragma`, `#ifdef`, `#ifndef`, `#endif` lines are accepted so headers with include guards load. |
| Output | `printf` formats like C and only ends a line at `\n`. `puts` and `putchar` work as in C. |
| `switch` | Integer and text cases, fall-through, `default`, and `break` out of the switch. |

What does not apply, because scripts work on values rather than raw memory:

- All integers are 64-bit while they live in a variable. Types document intent and control casts, but `int x = 0x1FFFFFFFF;` keeps all 33 bits. Cast when the width matters.
- There are no pointers into script memory. `char *p` holds a number, text or list like any other variable; use indexing (`s[i]`, `list[i]`) instead of `*p` and `p->field`.
- `struct`, `union`, `enum`, `typedef` and function-like macros are not part of the language. Use lists, and the [struct API](api.md#structs) for binary layouts.
- Floating point is not supported; `float` and `double` declare ordinary variables.

## Values

| Type | Written as | Notes |
| --- | --- | --- |
| number | `42`, `0x140001000`, `0b1010`, `1_000_000`, `'MZ'` | 64-bit signed integers. Character constants pack up to eight bytes. |
| text | `"hello\n"` | Escapes `\n \r \t \0 \\ \" \xHH \uHHHH`. `s[i]` is one character; negative indexes count from the end. |
| list | `[1, "two", [3]]` or `{ 1, 2 }` in a declaration | Any mix of values. `l[i]` reads and `l[i] = v` writes. |
| none | `none` or `null` | A missing value, such as the name of an unnamed address. |

`true` and `false` are 1 and 0. `0`, `""`, `[]` and `none` are false; everything else is true.

## Operators

C's operators with C's precedence: `+ - * / %`, `& | ^ ~ << >>`, `== != < <= > >=`, `&& || !`, `?:`, `=`, the compound assignments, and `++`/`--` before or after a variable. `+` also joins text (`"n=" + 5` is `"n=5"`) and concatenates lists. `==` compares text by content and lists element by element. Division by zero is an error.

## Built-in functions

| Function | Result |
| --- | --- |
| `printf(format, ...)` | Formatted output, as in C. A line is printed when `\n` is reached or the script ends. |
| `puts(text)`, `putchar(c)` | Text followed by a newline, and one character. |
| `print(a, b, ...)` | The values separated by spaces, as one line. |
| `msg(format, ...)` | Like `printf`, then ends the line. Kept for IDC habits. |
| `format(format, ...)` | Formatted text: `%d %i %u %x %X %o %b %c %s %p`, with `-`, `0`, `+`, `#`, width, `*` and precision. Length modifiers (`l`, `ll`, `h`, `z`) are accepted. |
| `len(x)` | Length of text or a list. |
| `str(x)`, `hex(n [, digits])`, `int(text [, radix])` | Conversions. `hex(255)` is `"0xFF"`. `int` reads `0x` and `0b` prefixes and gives `none` for bad text. |
| `chr(n)`, `ord(text)` | Character from a code, and the code of the first character. |
| `substr(t, start [, length])`, `find(t, part [, from])` | Slicing and searching. `find` gives -1 when the part is absent. |
| `replace(t, from, to)`, `upper(t)`, `lower(t)`, `trim(t)` | Text edits. |
| `split(t, separator)`, `join(list [, separator])` | Between text and lists. |
| `starts(t, prefix)`, `ends(t, suffix)`, `contains(t or list, x)` | Tests. |
| `array(n [, fill])` | A list of `n` copies of `fill` (0 if left out). |
| `append(l, v)`, `insert(l, i, v)`, `remove(l, i)`, `pop(l)` | List edits in place. |
| `copy(l)`, `reverse(l)`, `sort(l)`, `range([start,] stop [, step])` | List helpers. `sort` orders numbers and text. |
| `min(...)`, `max(...)`, `abs(n)` | Numbers, or `min`/`max` of a list. |
| `typeof(x)` | `"number"`, `"text"`, `"list"` or `"none"`. |
| `clock()` | Milliseconds, for timing. |
| `assert(test [, message])`, `error(message)`, `exit()` | Stop with an error, or stop quietly. |

## Speed

Scripts are compiled to x86-64 machine code by Plumb's own JIT when they start.

- Variables are resolved to fixed slots when the script loads, so compiled code reads and writes them directly.
- Arithmetic, comparisons, `++`, compound assignment and control flow run inline on numbers. Text, lists and errors call the same routines the interpreter uses, so results are identical in both modes.
- A ten-million-iteration loop takes about 30 ms, and `fib(27)` about 14 ms.
- A `switch` statement runs in the interpreter and the code around it stays compiled; `break`, `continue` and `return` inside it reach the compiled loop or function as usual.
- ARM64 builds, and any script the JIT cannot compile, run entirely in the interpreter.

## Errors

Errors name the file, line and column: `tag.psc(12,9): 'count' isn't defined. Declare it with var.` A script that does not parse does not run at all.