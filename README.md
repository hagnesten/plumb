# Plumb

A disassembler, decompiler and debugger written from scratch in C++, with no C runtime and no third-party code. It opens almost anything (Windows and Linux programs, firmware, Android apps, .NET and Java, WebAssembly, crash dumps, DOS executables and even IDA databases) and runs on Windows and Linux as a single executable.

![The listing with the inspector tab on the left and the output pane below](docs/media/listing.png)

## At a glance

| | |
| --- | --- |
| **Decompiles to C** | x86, x64, ARM64 and 16-bit x86, in Hex-Rays style output |
| **Decompiles to C#** | .NET assemblies, browsed in Manifold, Plumb's assembly browser |
| **Decompiles to Java** | Java classes and jars, and Android DEX |
| **Disassembles** | x86/x64 (all of AVX-512, AMX, APX aside), ARM64, ARM/Thumb-2, RISC-V, MIPS, PowerPC, 8051, AVR, 6502/65C02/65816, Z80, Game Boy SM83, MSP430, eBPF, 68k, SuperH, SPARC, Xtensa (ESP32), LoongArch, plus CIL, JVM, Dalvik and WebAssembly bytecode |
| **Opens** | PE, ELF, Mach-O, `.o` objects, .NET, `.class`/`.jar`, DEX/APK, WebAssembly, Intel HEX, S-records, raw firmware, DOS MZ/COM, boot sectors, NE, LE/LX, Windows minidumps, Linux core files, IDA `.i64`/`.idb` |
| **Debugs** | Windows processes, Linux processes (ptrace), and anything behind a GDB server: remote Linux, ARM, RISC-V and MIPS boards, emulators and whole virtual machines |
| **Scripts** | Plumb Script (with a JIT), Python (interpreter, JIT or AOT) and IDA's IDC |
| **Talks to** | IDA (opens its databases, runs IDC, imports and exports names), Ghidra (imports XML, exports scripts) and MCP clients |

## Screenshots

**C# from a .NET assembly.** Manifold lists the namespaces and types on the left, and the C view shows the method as C# with its `try`, `catch` and `finally`.

![A .NET method decompiled to C# next to the Manifold type tree](docs/media/manifold.png)

**Java from a jar.** The same tree for Java packages and classes, with the method decompiled to Java: `switch` statements, `try` and `catch`, and calls into other classes.

![A Java method decompiled from a jar, with the class tree on the left](docs/media/java.png)

**ARM64 to C.** A Linux ARM64 program decompiled like x64, with the real `strlen`, `printf` and `puts` calls resolved through the PLT.

![An ARM64 function decompiled to C](docs/media/arm64.png)

**A Windows crash dump.** The dump opens on the faulting instruction. The inspector shows every thread, the full call stack down to `RtlUserThreadStart`, and the registers, including x87 and SSE.

![A Windows minidump with the call stack and registers in the inspector](docs/media/dump.png)

**An IDA database.** Opening `notepad.exe.i64` brings over IDA's function names, comments and prototypes, and the decompiler uses them.

![An IDA database opened in Plumb, with IDA's names and comment in the C](docs/media/ida.png)

**WebAssembly to C.** A WebAssembly module decompiled to C over linear memory, with its `switch`, loops and indirect calls through the function table.

![A WebAssembly function decompiled to C](docs/media/wasm.png)

**A 16-bit boot sector.** Real-mode code at `0000:7C00` with `seg:off` addresses, and BIOS calls named, like `int 0x13 ; Disk: read sectors`.

![A boot sector disassembled as 16-bit code with BIOS calls named](docs/media/dos.png)

## Disassembly

- Table-driven x86 and x86-64 decoder for the legacy, VEX and EVEX encodings. That covers all of AVX-512 (including FP16, BF16, VNNI, VBMI and IFMA), AMX, AVX-VNNI and AVX-IFMA, SHA and SHA512, SM3 and SM4, GFNI, VAES, Key Locker, CET, TSX, SGX, VMX, SVM, SEV-SNP, TDX and FRED, plus AMD's 3DNow!, FMA4 and SSE4a. 16-bit real-mode code is decoded too, with segment overrides, far pointers and 64K wrap-around.
- Every opcode, prefix and operand form in the legacy, VEX and EVEX maps was compared with llvm-objdump in 32-bit and 64-bit mode. Of the 689,717 encodings both accept, 688,183 come out the same, and in the other 1,534 Plumb follows the Intel manual. Across 12.7 million instructions from 11 Windows system binaries, 99.992% match llvm-objdump exactly, and ntdll matches 100%.
- Other processors come from Plumb's own decoders: ARM64 (451 test cases), ARM32/Thumb-2 (525), RISC-V RV32/64 GC (586), MIPS32/64 in both byte orders (1,180) and PowerPC 32/64 with AltiVec and VSX (1,561). Small CPUs (8051, AVR, the 6502 family, Z80, SM83, MSP430, eBPF, 68k, SuperH, SPARC, Xtensa and LoongArch) are described as data tables on a shared pattern engine, with every opcode of the 8051, 6502 and SM83 under test.
- Text listing with full-width addresses, labels, function boundaries, alignment padding, string and import rows, switch tables and vtables. 16-bit files show `seg:off` addresses.
- The listing behaves like a text editor. Click to place a caret, drag or Shift-click to select any span and Ctrl+C copies exactly that.
- Number display per instruction: hex or decimal (H), character (R), binary (B) and float (F).
- Graph view (Space) with layered layout, colored edges, zoom, pan and a minimap.
- Stack strings built from immediate stores are put back together and shown next to the first store.
- Clicking a register, name or number marks every use of it in the listing, graph and C. Registers match across sizes, so `rcx` also marks `ecx` and `cl`.
- Hovering a call or jump target shows a peek of its first instructions, its string or its import.

## Formats

- **Windows:** PE32 and PE32+, including WOW64 and Windows on ARM. Matching PDBs load on open with Plumb's own PDB reader.
- **Linux:** ELF32 and ELF64 in both byte orders, relocatable `.o` objects laid out with their relocations applied, imports through every PLT and GOT form, and DWARF 2 to 5 for prototypes, structures and source lines. Separate debug files are found by build ID and `.gnu_debuglink`.
- **macOS:** Mach-O, fat binaries and chained fixups.
- **.NET:** every metadata table, IL bodies with their try and handler clauses, and generic names.
- **Java and Android:** `.class` files, `.jar` archives, DEX, multi-DEX APKs, and DEX inside vdex and OAT containers.
- **WebAssembly:** the MVP plus SIMD, threads, tail calls, exceptions, GC types, memory64 and multi-memory, with names from the name section.
- **Firmware:** Intel HEX and Motorola S-records, raw images loaded as any processor at any base (File > Load as raw, or `arm64 0x80000`), and Cortex-M and AVR vector tables that name the exception handlers and set the entry point.
- **DOS and early Windows:** MZ executables with relocations, COM files, MBR and FAT/NTFS boot sectors, NE with imports, resources and fixups, and LE/LX with compressed pages. About 270 DOS and BIOS interrupt calls are named, like `int 21h ; DOS: write string`.
- **Crash dumps:** Windows minidumps and Linux core files open on the faulting instruction. The notes give the exception, every thread's call stack (from unwind tables, frame pointers or a stack scan), registers including x87, SSE, AVX and AVX-512, loaded modules with their symbols and PDBs, and handle counts. Code missing from a dump is read from the original files on disk.
- **IDA databases:** `.i64`, `.idb` and `.i32` open directly with Plumb's own reader. It finds the original binary and brings over IDA's names, comments, function comments, prototypes, structs and function starts. It matches IDA's own exports on every database tested, up to 44 MB read in 83 ms.

## Analysis

- Multithreaded recursive descent seeded from the entry point, exports, TLS callbacks, `.pdata`, code pointers in data and prologue scans. A 19 MB code section is done in about 150 ms on 16 threads.
- Cross-references for calls, jumps, reads, writes and pointers, correct across address spaces larger than 4 GB. X lists the references to the name under the caret.
- Switch table recovery on every supported processor, including MSVC's image-relative and byte-index forms and 16-bit `jmp cs:[bx+table]` tables.
- RTTI class recovery: class names, base classes, vtables and virtual functions, named `Class::vftable` and `Class::vfunc_N`. Tools > Export classes as C++ writes them as a header.
- Library recognition: about 6,000 MSVC CRT and STL functions, plus 2,312 glibc and libstdc++ functions in stripped static Linux binaries (414 of 1,009 functions named in a fresh static hello world). Tools > Learn names from this file teaches Plumb any library you have symbols for.
- Language runtimes: Go function names from the pclntab (Go 1.2 and later), and Itanium, MSVC and both Rust symbol schemes demangled, with Rust hashes hidden in short names.
- Type libraries: Plumb parses C headers with its own preprocessor and parser. The whole of `windows.h` (311,640 lines across 159 files) loads in about 0.4 seconds with zero problems, and its struct layouts match MSVC and gcc on 43,436 checked sizes and offsets. Tools > Load C header adds a header's structs to Structures and its prototypes to matching functions.
- Function queries in the command line: `functions where calls VirtualAlloc and size > 0x100 and not thunk`.
- Search everything (Ctrl+Shift+F), XOR decoding, a signature maker and finder in IDA, x64dbg, code and byte-array styles, and build comparison that pairs functions between two versions of a file.
- Ctrl+Alt+E runs a function in Plumb's own x86 emulator without starting the program, which recovers strings decrypted at run time.

## Decompilers

- **C** for x86, x64, ARM64 and 16-bit x86. F5 shows a function as C, and Tab switches between C and disassembly.
- The output reads like Hex-Rays: `__int64 __fastcall` signatures, `_DWORD` and the other IDA types, `a1` and `v1` names with their register or stack slot beside them, and two-space indentation with braces on their own lines. It's checked against IDA 8.3's decompiler on real binaries.
- Calls to about 900 Windows and C runtime functions type their arguments and the variables around them, like `HANDLE FileW = CreateFileW(...)`. Linux syscalls and glibc calls are named too.
- ARM64 is decompiled through the same pipeline as x64: AAPCS64 calls, stack canaries hidden, `__ldxr`/`__stxr` atomics, and about 125 NEON operations as ACLE intrinsics like `vaddq_s32`.
- Structured output: `if`/`else` chains, `while`, `do`/`while`, `switch` and `goto` only as a last resort.
- Rename a variable (N) or set its type (Y) and the function decompiles again. Y on the function name edits the whole prototype, and callers pick up the change.
- Press S on a pointer variable to build a struct from how the function uses it, then edit its fields right in the C.
- **C#** for .NET in Manifold: `try`/`catch`/`finally`, loops, `switch`, ternaries, `??`, array initializers, properties, events and whole classes. All 25,315 methods of mscorlib decompile without a failure.
- **Java** for `.class`, `.jar` and DEX files.

## Manifold

Manifold is Plumb's .NET assembly browser. When the open file is a .NET assembly, the Classes panel becomes a tree of namespaces, types and members with their signatures. Clicking a method opens its C#, and clicking a type opens the whole class.

## Fitting and Gauge

- **Fitting** (Ctrl+5) is a live view of a process's memory. Each row reads as hex, int32, float, double, pointer or text. You can follow pointers, overlay a structure, label vtables, and turn rows into a new structure with C.
- **Gauge** is the value scanner under it: first and next scans for exact, changed, unchanged, increased and decreased values, across every writable region.

## Debugger

- F9 starts the program and stops at its entry point. F7 steps into, F8 steps over, Shift+F8 steps out, F4 runs to the cursor, F12 pauses and Ctrl+F2 stops.
- Windows processes (64-bit and WOW64) and DLLs, and Linux processes through Plumb's own ptrace debugger.
- **GDB remote:** type `host:port` in Attach (Ctrl+Alt+P) to debug through any GDB server: gdbserver on a Linux box, QEMU, an embedded board or a whole virtual machine. Plumb reads the target's register layout from the server itself, so x86, x86-64, ARM64, ARM, RISC-V and MIPS targets get their real registers, the right breakpoint sizes, and step over and step out that understand each processor's calls.
- Breakpoints (F2) with conditions (Shift+F2), four hardware breakpoints and watchpoints (Alt+F2), and coverage runs (Shift+F9) that mark every block that ran.
- While paused, the inspector shows registers, the call stack, the top of the stack with return addresses named, watch expressions and loaded modules. The hex view shows live memory and typing writes to it.

## Patching

- Ctrl+Alt+A assembles an instruction over the one under the caret, in 64-bit, 32-bit or 16-bit code. Ctrl+Alt+B writes raw bytes and Ctrl+Alt+R reverts.
- Patched addresses turn yellow and the image is analyzed again in the background. Patch > Write patched copy saves a patched file beside the original, which is never touched.

## Working with IDA and Ghidra

- Open IDA databases directly (`.i64`, `.idb`, `.i32`).
- Run IDA's IDC scripts: `.idc` files run like any other script, with IDA 7 and 8 built-ins and their old names mapped onto Plumb's analysis.
- Import names, comments, function comments and prototypes from IDA `.idc` dumps and Ghidra XML exports, rebased when the image base differs, alongside `.map` files and `nm` output.
- Export names, comments and prototypes as an IDC script for IDA or a Python script for Ghidra, and structures as a C header.

## Workspace

- Up to 16 tabs across two split panes. Each tab is a listing, graph, C, hex, headers, call graph or Fitting view.
- The browser holds functions, imports, exports, strings, sections, classes, structures, references, search results, notes, compare and the inspector, and docks to any side.
- Ctrl+S saves a `.plumb` project next to the binary with names, comments, bookmarks, number formats, variables, types, prototypes, structs, breakpoints and patches.
- Undo and redo for every edit, with a named history (Ctrl+H).
- Command palette (Ctrl+Shift+P), go to address or name (G), and a command line in the output pane.
- Dark and light themes, fonts in Settings (Ctrl+,) and every color in Colors (Ctrl+Shift+,).

| | |
| --- | --- |
| ![C view](docs/media/pseudocode.png) | ![Graph view](docs/media/graph.png) |
| ![Classes recovered from RTTI, with a vtable in the listing](docs/media/classes.png) | ![Paused at a breakpoint, with registers in the inspector tab](docs/media/debugger.png) |
| ![Call graph](docs/media/calls.png) | ![An instruction assembled over the original, with the patched bytes in yellow](docs/media/patch.png) |

![The light theme with C and disassembly side by side](docs/media/light.png)

## Scripting

Three languages run inside Plumb, and all of them reach everything Plumb knows: functions, names, comments, prototypes, instructions, cross-references, strings, sections, imports, bytes, patches, structures and the decompiled C.

**Plumb Script** (`.psc`) is a C-like language with its own lexer, parser, interpreter and x86-64 JIT. A ten-million-iteration loop takes about 30 ms.

```c
var users = callers(locate("VirtualAlloc"));

for (var i = 0; i < len(users); i++)
    set_name(users[i], format("allocates_%d", i));
```

**Python** (`.py`) is Plumb's own Python implementation, with `import plumb`. A `# plumb: jit`, `# plumb: aot` or `# plumb: interpret` line picks how it runs.

**IDC** (`.idc`) runs IDA scripts unchanged, including classes, exceptions and string slicing.

Alt+F7 runs a script file and Ctrl+F7 runs it again. You can also drop a script on the window, type `run file.psc` in the command line, or call the MCP `run_script` tool. Errors point at the exact line and column, and a whole script is one undo step. [docs/scripting.md](docs/scripting.md) covers the languages and the full API.

## MCP server

`Plumb.exe --mcp [file]` runs Plumb without a window as an MCP server over standard input and output, so an AI assistant can explore a binary with the same analysis, names and decompiler as the app. Add it to any MCP client's settings:

```
{ "command": "C:\\tools\\Plumb.exe", "args": [ "--mcp" ] }
```

The tools are `open_binary`, `binary_info`, `list_functions`, `disassemble`, `decompile`, `xrefs_to`, `calls_from`, `list_strings`, `list_imports`, `list_exports`, `search_code`, `query_functions`, `read_bytes`, `emulate`, `compare_with`, `rename`, `set_comment`, `set_note`, `set_prototype`, `run_script` and `save_project`. Edits made through it go into the same `.plumb` project the app opens.

## Keys

| Key | Action | Key | Action |
| --- | --- | --- | --- |
| G | Go to address or name | F5 | Decompile |
| Space | Graph or text | Tab | Switch between C and disassembly |
| X | References | N | Rename |
| Y | Set type or prototype | ; or / | Comment |
| H R B F | Number format | Ctrl+D | Bookmark |
| \\ | Hide casts in C | Ctrl+Num − / + | Collapse or expand locals |
| Ctrl+, | Settings | Ctrl+Shift+, | Colors |
| Alt+F7 | Run script file | Ctrl+F7 | Run the last script again |
| F9 | Start or continue | F7 / F8 | Step into / over |
| F2 | Breakpoint | Ctrl+F2 | Stop debugging |
| Shift+F8 | Step out | F4 | Run to cursor |
| Alt+F2 | Hardware breakpoint | Ctrl+Alt+P | Attach to a process or GDB server |
| Ctrl+5 | Fitting and Gauge | Ctrl+H | Undo history |
| Ctrl+Alt+S | Make signature | Ctrl+Alt+F | Find signature |
| S | Struct from variable | Alt+7 | Structures |
| Ctrl+Alt+A | Assemble | Ctrl+Alt+B | Patch bytes |
| Ctrl+Alt+R | Revert patch | Ctrl+Alt+X | Decode XOR |
| Ctrl+Shift+F | Search everything | Ctrl+4 | Call graph |
| Ctrl+I | Inspector | Alt+1 to Alt+9 | Browser tabs |
| Ctrl+B | Show or hide the browser | Ctrl+J | Show or hide the output |
| Ctrl+S | Save project | Ctrl+Z / Ctrl+Y | Undo / redo |
| Ctrl+1 / 2 / 3 | New listing, hex or headers tab | Ctrl+\\ | Split |
| Shift+N | Function note | Alt+0 | Notes and bookmarks |
| Shift+F9 | Run with coverage | Shift+F2 | Breakpoint condition |
| Ctrl+Alt+E | Emulate function | | |

## Building

You need Visual Studio 2022 (any edition, or the Build Tools) with the **Desktop development with C++** workload and **C++ Clang tools for Windows**, plus a Windows 10 or 11 SDK.

**Windows:** open `plumb.sln` and build Release x64, or from a developer prompt:

```
msbuild plumb.sln -p:Configuration=Release -p:Platform=x64
```

The executable lands in `build\release\Plumb.exe`. Pass a file path to open it on startup, or drop a file on the window. `--software` renders on the CPU when the graphics driver misbehaves.

**Linux:** the same toolchain cross-builds a static Linux executable with Plumb's own X11 client, software renderer and font engine:

```
msbuild props\unix.proj
```

It lands in `build\release\linux\plumb` and needs nothing installed on the Linux side.

## Support

Support open source reverse engineering: `bc1q8fdk4vnea7syk4chnjqayfdgphads2pv8kc3zz`
