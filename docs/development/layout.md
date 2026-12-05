# Source layout

Everything is under `src`. Each top-level folder is one component with its own namespace.

| Folder | Contents |
| --- | --- |
| `base` | Containers, text, formatting, sorting, hashing, compression, JSON, clocks and file helpers used everywhere. |
| `runtime` | The program entry point, memory allocator and the compiler helpers that replace the C runtime. |
| `platform` | Windows and Linux backends for files, memory, threads, processes, the clock, the desktop and the network. |
| `loader` | File formats: PE, ELF, Mach-O, .NET metadata, Java, DEX, WebAssembly, DOS and NE/LE, firmware images, Intel HEX, minidumps and core files, DWARF, PDB lookup, IDA databases, resources and images. |
| `inspect` | The binary inspector behind Binary info: header reports, entropy, signatures and certificates, packer and compiler detection, and the rule matcher. |
| `x86`, `arm32`, `arm64`, `riscv`, `mips`, `ppc` | Instruction decoders, instruction models and printers. `x86` also has the 64-bit and 16-bit assemblers. |
| `cpus`, `isa` | A table-driven processor layer and the processors built on it: 8051, AVR, 6502, Z80, SM83, MSP430, eBPF, 68k, SuperH, SPARC, Xtensa, LoongArch. |
| `cil`, `jvm`, `dalvik`, `wasm` | Bytecode decoders and printers. |
| `analysis` | Function discovery, basic blocks, cross-references, switch tables, signatures, runtime library names, RTTI classes and per-processor analysis. |
| `decompiler` | Lifting machine code to an intermediate form, the structuring and type passes, C emission, prototypes, the type library bank and the managed-code decompilers. |
| `typelib` | A C preprocessor, parser and layout engine that builds type libraries from real headers, and their file format. |
| `demangle` | MSVC, Itanium and Rust name demanglers. |
| `debugger` | The Windows debugger, the Linux ptrace debugger and the GDB remote-protocol client, sharing one session model. |
| `gauge` | The memory scanner: value scans, pointer scans, the address list and process access. |
| `fitting` | The structure editor model: classes, typed fields, address expressions, type guessing and C export. |
| `procinfo` | Process, thread, module, memory region, handle, heap and environment information. |
| `script` | Plumb Script: lexer, parser, resolver, interpreter, JIT and built-in functions. |
| `python` | Plumb's Python 3 implementation, with interpreter, JIT and AOT modes. |
| `idc` | The IDC interpreter and its IDA-compatible built-ins. |
| `render` | The Direct3D and software renderers, the canvas, fonts, icons and shaders. |
| `ui` | The application: windows, panes, views, panels, menus, commands, settings, scripting bridges and the MCP server. |
| `host` | Process startup for each platform, and the headless test and capture modes. |
| `precompiled` | The precompiled headers used by the interface and system code. |

The project files list every file explicitly; see [code style](code-style.md) for the rules on adding them.
