# Testing

## Self-tests

```
build\debug\windows\Plumb.exe --self-test results.txt
```

Runs every suite and writes one line per suite, ending in `failures N`. The suites cover the instruction decoders and printers for every processor, the assemblers, the loaders, the demanglers, DWARF and IDA database readers, the Python, IDC and Plumb Script engines, the type libraries, the binary inspector, Gauge, Fitting, process information and the debugger. A change is finished when the result is `failures 0`.

Suites live next to the code they test, in a `tests` folder: `src/inspect/tests`, `src/script/tests`, `src/decompiler/typebank/tests`. Each exposes `self_test ( wchar_t* report, int32_t room )` returning the number of failures, and is called from `src/host/self_test`.

## Headless screenshots

```
Plumb.exe --capture shots\name --size 1500x900 --script "open file.exe; wait 3; run 18; frames 6; shot headers"
```

Drives the interface without a window and saves PNG files. Every visual change is checked with a capture. Script commands:

| Command | Effect |
| --- | --- |
| `open path` | Opens a file. |
| `wait seconds`, `frames n` | Advances time by seconds (60 frames each) or by frames. |
| `run index` | Runs a command by its index in the command table. |
| `key name` | Presses a key or chord, such as `ctrl+5`, `enter`, `f9`. |
| `type text` | Types text. `_` types a space. |
| `click x y`, `move x y` | Clicks or moves the mouse in window coordinates. |
| `attach pid` | Attaches Gauge to a running process. |
| `idle seconds label` | Simulates the window loop for that long and appends the number of frames drawn to `<name>_bench.txt`. Used to check that idle views do not redraw needlessly. |
| `shot name` | Saves `<name>_<shot>.png`. |

Commands are separated by `;`.

## Scripts

```
Plumb.exe --psc script.psc --open file.exe --out output.txt
```

Runs a Plumb Script, Python or IDC file against a binary and writes what it printed. Regression scripts compare this output with a saved copy.

## Decompiler output

```
Plumb.exe --decompile file.exe --out functions.c [--count n] [--function address]
```

Decompiles functions in call order and writes the C with timings. Comparing this output with another decompiler's on the same binaries is how decompiler changes are measured.

## Before committing

1. Debug builds without errors and `--self-test` reports `failures 0`.
2. The script regression outputs match.
3. Release and Linux build, and their sizes are recorded.
4. Visual changes have been checked in a capture.
