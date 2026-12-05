# Plumb

Plumb is a disassembler, decompiler, debugger and memory analysis tool for Windows and Linux. It is written in C++ without the C runtime or third-party libraries and ships as a single executable.

![Listing with the inspector and output panes](docs/media/listing.png)

## Supported targets

| Area | Coverage |
| --- | --- |
| Decompilation to C | x86, x64, ARM64, 16-bit x86 |
| Decompilation to C# | .NET assemblies (Manifold) |
| Decompilation to Java | `.class`, `.jar`, DEX |
| Disassembly | x86/x64 including AVX-512, AMX and APX; ARM64; ARM/Thumb-2; RISC-V; MIPS; PowerPC; 8051; AVR; 6502/65C02/65816; Z80; SM83; MSP430; eBPF; 68k; SuperH; SPARC; Xtensa; LoongArch; CIL, JVM, Dalvik and WebAssembly bytecode |
| File formats | PE, ELF, Mach-O, relocatable objects, .NET, `.class`/`.jar`, DEX/APK, WebAssembly, Intel HEX, S-records, raw images, DOS MZ/COM, boot sectors, NE, LE/LX, Windows minidumps, Linux core files, IDA `.i64`/`.idb`/`.i32` |
| Debugging | Windows processes, Linux processes (ptrace), GDB remote targets |
| Memory tools | Gauge (value and pointer scanning), Fitting (class reconstruction) on any running process |
| Scripting | Plumb Script (JIT), Python (interpreter, JIT or AOT), IDC |
| Interoperability | IDA databases and IDC, Ghidra XML and scripts, MCP |

## Screenshots

![.NET method decompiled to C# next to the Manifold type tree](docs/media/manifold.png)

![Java method decompiled from a jar](docs/media/java.png)

![ARM64 function decompiled to C](docs/media/arm64.png)

![Windows minidump with call stack and registers](docs/media/dump.png)

![IDA database with imported names and comments](docs/media/ida.png)

![WebAssembly function decompiled to C](docs/media/wasm.png)

![16-bit boot sector with named BIOS calls](docs/media/dos.png)

## Disassembly

- Table-driven x86/x86-64 decoder for legacy, VEX and EVEX encodings, including AVX-512 (FP16, BF16, VNNI, VBMI, IFMA), AMX, AVX-VNNI, AVX-IFMA, SHA/SHA512, SM3/SM4, GFNI, VAES, Key Locker, CET, TSX, SGX, VMX, SVM, SEV-SNP, TDX, FRED, 3DNow!, FMA4 and SSE4a. Real-mode code with segment overrides and far pointers.
- Validated against llvm-objdump: 688,183 of 689,717 encodings identical (the remaining 1,534 follow the Intel SDM); 99.992% identical over 12.7 million instructions from 11 Windows system binaries.
- Native decoders for ARM64, ARM32/Thumb-2, RISC-V RV32/64GC, MIPS32/64 (both byte orders) and PowerPC 32/64 with AltiVec and VSX. Small CPUs are described as data tables on a shared pattern engine.
- Listing with labels, function boundaries, padding, strings, imports, switch tables and vtables; `seg:off` addresses for 16-bit code.
- Per-operand number formats: hex, decimal, character, binary, float.
- Graph view with layered layout, zoom, pan and minimap.
- Stack string reconstruction, symbol highlighting across register widths, and hover previews for branch targets.

## Formats

- **PE:** PE32/PE32+, WOW64, Windows on ARM. PDB files are read by Plumb's own reader.
- **ELF:** 32/64-bit, both byte orders, relocatable objects with relocations applied, all PLT/GOT forms, DWARF 2–5. Separate debug files by build ID and `.gnu_debuglink`.
- **Mach-O:** thin and fat binaries, chained fixups.
- **.NET:** all metadata tables, IL bodies with exception clauses, generics.
- **Java/Android:** `.class`, `.jar`, DEX, multi-DEX APK, vdex/OAT.
- **WebAssembly:** MVP, SIMD, threads, tail calls, exceptions, GC, memory64, multi-memory, name section.
- **Firmware:** Intel HEX, S-records, raw images at any base, Cortex-M and AVR vector tables.
- **DOS/Win16:** MZ with relocations, COM, MBR and FAT/NTFS boot sectors, NE, LE/LX. About 270 DOS and BIOS interrupt services are named.
- **Crash dumps:** Windows minidumps and Linux core files: exception record, per-thread call stacks, registers up to AVX-512, modules with symbols, handle counts.
- **IDA databases:** names, comments, prototypes, structures and function starts from `.i64`/`.idb`/`.i32`, verified against IDA's own exports.

## Analysis

- Multithreaded recursive descent from the entry point, exports, TLS callbacks, `.pdata`, data code pointers and prologue scans.
- Cross-references for calls, jumps, reads, writes and pointers.
- Switch table recovery on all supported processors.
- RTTI class recovery with vtables and virtual functions; export as a C++ header.
- Library recognition: about 6,000 MSVC CRT/STL functions and 2,312 glibc/libstdc++ functions. Custom signature sets can be learned from any file with symbols.
- Go pclntab names; Itanium, MSVC and Rust demangling.
- C header parser with its own preprocessor: all of `windows.h` (311,640 lines) loads in about 0.4 s; layouts match MSVC and GCC on 43,436 checked sizes and offsets.
- Function queries, for example `functions where calls VirtualAlloc and size > 0x100 and not thunk`.
- Global search, XOR decoding, signature generation and search (IDA, x64dbg, code and byte formats), version comparison, and an x86 emulator for running single functions.

## Decompilers

- **C** for x86, x64, ARM64 and 16-bit x86, in Hex-Rays conventions (`__int64 __fastcall`, `_DWORD`, `a1`/`v1`), compared against IDA 8.3 on real binaries.
- Argument and variable typing from about 900 Windows and CRT prototypes; Linux syscalls and glibc calls named.
- ARM64 through the same pipeline: AAPCS64, exclusive-access atomics, about 125 NEON operations as ACLE intrinsics.
- Structured control flow (`if`/`else`, `while`, `do`/`while`, `switch`), with `goto` only where required.
- Interactive renaming, retyping and prototype editing; structure creation from pointer usage.
- **C#** for .NET: exception handling, loops, `switch`, `foreach`, `using`, `lock`, lambdas, `async`/`await`, iterators, properties, events and full types. All 25,315 methods of mscorlib decompile.
- **Java** for `.class`, `.jar` and DEX.

## Gauge

Memory scanner (Ctrl+6). Works on any running process opened from its process list, or on the process under the debugger.

- Value types: 1/2/4/8-byte integers, float, double, ASCII and UTF-16 text (optionally case-insensitive), byte patterns with full and nibble wildcards.
- First scan: exact, greater than, less than, range, unknown initial value.
- Next scan: exact, greater, less, range, changed, unchanged, increased, decreased, increased by, decreased by.
- Float comparisons are rounded to the number of decimals entered.
- Aligned or unaligned scanning, optional restriction to writable memory.
- Multithreaded; a 3 GB process is scanned in about 0.5 s.
- Address list with descriptions, value editing and freezing, saved in the project.
- Pointer scanning: finds module-relative pointer paths to an address, sorted by depth, with rescans to keep only paths that still resolve.

## Fitting

Class reconstruction over live memory (Ctrl+5), in the style of ReClass.

- Field types: hex 8–64, signed and unsigned integers, bool, float, double, Vector2/3/4, 3×3 and 4×4 matrices, inline ASCII and UTF-16, `char*`, `wchar_t*`, class pointers, nested classes, arrays of any type or class, vtables and function pointers.
- Class addresses are expressions: `game.exe+1A2B0`, `[game.exe+10]+18`, nested dereferences.
- Retype keeps the layout: smaller types leave hex padding, larger types absorb the following fields.
- Reordering by drag or Ctrl+Up/Down, insertion and removal of fields.
- Pointers, nested classes, arrays and vtables expand inline. Following an untyped pointer creates a new class at the target and guesses its fields.
- Type guessing from memory: vtables, function and data pointers, string pointers, inline text, floats, doubles and integers.
- Live values with change highlighting; vtable entries named from the symbol table.
- Export as a C header (with nested-class ordering and size assertions) or directly into the decompiler's structure types.

## Debugger

- Start (F9), step into (F7), step over (F8), step out (Shift+F8), run to cursor (F4), pause (F12), stop (Ctrl+F2).
- Windows processes and DLLs (x64 and WOW64) and Linux processes through Plumb's own ptrace implementation.
- GDB remote protocol: any `host:port` in Attach (Ctrl+Alt+P). Register layouts are read from the server, covering x86, x86-64, ARM64, ARM, RISC-V and MIPS.
- Software breakpoints with conditions, four hardware breakpoints and watchpoints, coverage runs.
- Registers, call stack, stack view with named return addresses, watch expressions and loaded modules while paused.

## Patching

- Assemble over an instruction (Ctrl+Alt+A) in 64-, 32- or 16-bit code, write bytes (Ctrl+Alt+B), revert (Ctrl+Alt+R).
- Patched bytes are highlighted and the image is re-analyzed. Patch > Write patched copy writes a new file; the original is not modified.

## IDA and Ghidra

- Opens IDA databases directly.
- Runs IDC scripts with IDA 7 and 8 built-ins.
- Imports names, comments and prototypes from IDC dumps, Ghidra XML, `.map` files and `nm` output, with rebasing.
- Exports names, comments and prototypes as IDC or Ghidra Python, and structures as a C header.

## Workspace

- Up to 16 tabs in two split panes: listing, graph, C, hex, headers, call graph, Fitting and Gauge.
- Dockable browser: functions, imports, exports, strings, sections, classes, structures, references, search, notes, comparison and inspector.
- Projects (`.plumb`) store names, comments, bookmarks, number formats, variables, types, prototypes, structures, breakpoints, patches, Fitting classes and the Gauge address list.
- Undo and redo with a named history (Ctrl+H), command palette (Ctrl+Shift+P), command line.
- Dark and light themes with configurable fonts and colors.

| | |
| --- | --- |
| ![C view](docs/media/pseudocode.png) | ![Graph view](docs/media/graph.png) |
| ![Recovered classes](docs/media/classes.png) | ![Debugger paused at a breakpoint](docs/media/debugger.png) |
| ![Call graph](docs/media/calls.png) | ![Patched instruction](docs/media/patch.png) |

## Scripting

All three languages have access to functions, names, comments, prototypes, instructions, cross-references, strings, sections, imports, bytes, patches, structures and decompiled output.

- **Plumb Script** (`.psc`): C-like language with an interpreter and an x86-64 JIT.
- **Python** (`.py`): Plumb's own implementation with `import plumb`; interpreted, JIT or AOT per script.
- **IDC** (`.idc`): IDA scripts run unmodified.

```c
var users = callers(locate("VirtualAlloc"));

for (var i = 0; i < len(users); i++)
    set_name(users[i], format("allocates_%d", i));
```

Scripts run with Alt+F7, rerun with Ctrl+F7, or by dropping the file on the window. See [docs/scripting](docs/scripting/README.md) for the three languages and the API.

## MCP server

`Plumb.exe --mcp [file]` runs headless as an MCP server over standard input and output.

```
{ "command": "C:\\tools\\Plumb.exe", "args": [ "--mcp" ] }
```

Tools: `open_binary`, `binary_info`, `list_functions`, `disassemble`, `decompile`, `xrefs_to`, `calls_from`, `list_strings`, `list_imports`, `list_exports`, `search_code`, `query_functions`, `read_bytes`, `emulate`, `compare_with`, `rename`, `set_comment`, `set_note`, `set_prototype`, `run_script`, `save_project`.

## Keys

| Key | Action | Key | Action |
| --- | --- | --- | --- |
| G | Go to address or name | F5 | Decompile |
| Space | Graph or text | Tab | Switch between C and disassembly |
| X | References | N | Rename |
| Y | Set type or prototype | ; or / | Comment |
| H R B F | Number format | Ctrl+D | Bookmark |
| \\ | Hide casts | Ctrl+Num − / + | Collapse or expand locals |
| Ctrl+, | Settings | Ctrl+Shift+, | Colors |
| Alt+F7 | Run script | Ctrl+F7 | Rerun script |
| F9 | Start or continue | F7 / F8 | Step into / over |
| F2 | Breakpoint | Ctrl+F2 | Stop debugging |
| Shift+F8 | Step out | F4 | Run to cursor |
| Alt+F2 | Hardware breakpoint | Ctrl+Alt+P | Attach |
| Ctrl+5 | Fitting | Ctrl+6 | Gauge |
| Ctrl+H | Undo history | S | Structure from variable |
| Ctrl+Alt+S | Make signature | Ctrl+Alt+F | Find signature |
| Ctrl+Alt+A | Assemble | Ctrl+Alt+B | Patch bytes |
| Ctrl+Alt+R | Revert patch | Ctrl+Alt+X | Decode XOR |
| Ctrl+Shift+F | Search everything | Ctrl+4 | Call graph |
| Ctrl+I | Inspector | Alt+1 to Alt+9 | Browser tabs |
| Ctrl+B | Toggle browser | Ctrl+J | Toggle output |
| Ctrl+S | Save project | Ctrl+Z / Ctrl+Y | Undo / redo |
| Ctrl+1 / 2 / 3 | New listing, hex or headers tab | Ctrl+\\ | Split |
| Shift+N | Function note | Alt+0 | Notes and bookmarks |
| Shift+F9 | Coverage run | Shift+F2 | Breakpoint condition |
| Ctrl+Alt+E | Emulate function | Alt+7 | Structures |

## Building

Requirements: Visual Studio 2022 or the Build Tools with the C++ desktop workload and the Clang tools for Windows, and a Windows 10/11 SDK.

Windows:

```
msbuild plumb.sln -p:Configuration=Release -p:Platform=x64
```

Output: `build\release\windows\Plumb.exe`. `--software` selects the CPU renderer.

Linux (static executable with its own X11 client, renderer and font engine, cross-built from Windows):

```
msbuild props\unix.proj
```

Output: `build\release\linux\plumb`.

## Support

`bc1q8fdk4vnea7syk4chnjqayfdgphads2pv8kc3zz`
