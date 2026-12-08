# Plumb

Plumb is a disassembler, decompiler, debugger and memory analysis tool for Windows and Linux. It is written in C++ without the C runtime or third-party libraries and ships as a single executable.

![Listing with the inspector and output panes](docs/media/listing.png)

## Supported targets

| Area | Coverage |
| --- | --- |
| Decompilation to C | x86, x64, ARM64, ARM32/Thumb-2, RISC-V 32/64, MIPS 32/64, PowerPC 32/64, 16-bit x86, WebAssembly, eBPF, LoongArch64, Nios II, Xtensa, MSP430, SuperH, SPARC V8 and V9, 68k and ColdFire, s390x, ARCv2, V850, M32R, AVR, TriCore, PIC16, 8051, 6502/65C02/65816, Z80, SM83, Hexagon |
| Decompilation to C# | .NET assemblies (Manifold) |
| Decompilation to Java | `.class`, `.jar`, DEX |
| Disassembly | x86/x64 including AVX-512, AMX and APX; ARM64; ARM/Thumb-2; RISC-V; MIPS; PowerPC; 8051; AVR; 6502/65C02/65816; Z80; SM83; MSP430; eBPF; 68k; SuperH; SPARC; Xtensa; LoongArch; s390x; ARCv2; Hexagon with HVX and duplex packets; TriCore 1.6.2; Nios II; PIC16; V850; M32R; CIL, JVM, Dalvik, WebAssembly, Python `.pyc` and Lua/LuaJIT bytecode |
| File formats | PE, ELF, Mach-O, dyld shared caches, relocatable objects, .NET, `.class`/`.jar`, DEX/APK/OAT/vdex, WebAssembly, UEFI volumes and TE images, U-Boot, device trees and FIT, gzip and bzImage kernels, Intel HEX, S-records, raw images, DOS MZ/COM, boot sectors, NE, LE/LX, Windows minidumps, Linux core files, IDA `.i64`/`.idb`/`.i32` |
| Debugging | Windows processes, Linux processes (ptrace), GDB remote targets on x86-64, ARM64, ARM, RISC-V, MIPS and PowerPC |
| Memory tools | Gauge (value and pointer scanning), Fitting (class reconstruction) on any running process |
| Scripting | Plumb Script, Python and IDC, each with a JIT and interpreter fallback |
| Interoperability | IDA databases and IDC, Ghidra XML and scripts, MCP |

## Screenshots

![.NET method decompiled to C# next to the Manifold type tree](docs/media/manifold.png)

![Java method decompiled from a jar](docs/media/java.png)

![ARM64 function decompiled to C](docs/media/arm64.png)

![Windows minidump with call stack and registers](docs/media/dump.png)

![IDA database with imported names and comments](docs/media/ida.png)

![WebAssembly function decompiled to C](docs/media/wasm.png)

![16-bit boot sector with named BIOS calls](docs/media/dos.png)

![Hexagon listing with inline call targets, inferred arguments and a named system call](docs/media/hexagon.png)

## Disassembly

- Table-driven x86/x86-64 decoder for legacy, VEX and EVEX encodings, including AVX-512 (FP16, BF16, VNNI, VBMI, IFMA), AMX, AVX-VNNI, AVX-IFMA, SHA/SHA512, SM3/SM4, GFNI, VAES, Key Locker, CET, TSX, SGX, VMX, SVM, SEV-SNP, TDX, FRED, 3DNow!, FMA4 and SSE4a. Real-mode code with segment overrides and far pointers.
- Validated against llvm-objdump: 688,183 of 689,717 encodings identical (the remaining 1,534 follow the Intel SDM); 99.992% identical over 12.7 million instructions from 11 Windows system binaries.
- Native decoders for ARM64, ARM32/Thumb-2, RISC-V RV32/64GC, MIPS32/64 (both byte orders) and PowerPC 32/64 with AltiVec and VSX. The other processors are described as data tables on a shared pattern engine, which also gives each of them an assembler, switch table recovery and its calling convention.
- Table-driven processors checked against LLVM's disassembler test vectors: Hexagon 1,394/1,394 packets, eBPF 424/424, Xtensa 262/265, MSP430 23/24, s390x 9,837/10,727 including the vector facility, ARCv2 333/363 (29 more differ only in printing branch targets as addresses), m68k 86/130, SPARC V9 524/626 including VIS 1-3, crypto and OSA2011, with ASI, prefetch and membar names. All 26 assemblers round-trip 132,321 sampled encodings with no mismatch, including 68k `movem` lists and 68020 memory-indirect addressing.
- Switch tables are recovered on every table-driven processor, including Hexagon `jumpr` through `memw` tables, TriCore `ji` into jump stubs, s390x `br` through 8-byte tables and ARC `ld.as`/`j`.
- TriCore covers the 1.6.2 (AURIX) instruction set in its 16- and 32-bit forms, with core registers named in `mfcr`/`mtcr` and the EABI's `%d4`-`%d7`/`%a4`-`%a7` arguments.
- Hexagon is generated from LLVM's instruction definitions: packets with branch targets relative to the packet start, constant extenders folded into `##` immediates, new-value operands resolved to their producer, duplex sub-instructions, and `trap0` system calls named.
- Python `.pyc` from 3.8 to 3.14 and Lua 5.1 to 5.4 and LuaJIT chunks disassemble with named functions, constants and nested closures.
- Listing with labels, function boundaries, padding, strings, imports, switch tables and vtables; `seg:off` addresses for 16-bit code.
- Per-operand number formats: hex, decimal, character, binary, float.
- Graph view with layered layout, zoom, pan and minimap.
- Stack string reconstruction, symbol highlighting across register widths, and hover previews for branch targets.

## Processors

| Processor | Decoder | Assembler | Switch tables | Calling convention | C decompiler |
| --- | --- | --- | --- | --- | --- |
| x86, x86-64, 16-bit x86 | native | yes | yes | Win64, System V, cdecl/stdcall/fastcall/thiscall | yes |
| ARM64 | native | | yes | AAPCS64 | yes |
| PowerPC 32/64 | native | | yes | SysV, ELFv1, ELFv2 | yes |
| ARM32/Thumb-2 | native | | yes | AAPCS, hard and soft float | yes |
| RISC-V 32/64 | native | | yes | LP64D, ILP32D | yes |
| MIPS 32/64 | native | | yes | o32, n32, n64 | yes |
| eBPF, LoongArch64, Nios II, Xtensa, MSP430, SuperH, SPARC V8, 68k, s390x, ARCv2, V850, M32R | table | yes | yes | yes | yes |
| 8051, AVR, 6502/65C02/65816, Z80, SM83 | table | yes | yes | yes | yes |
| ColdFire, SPARC V9 | table | yes | yes | yes | yes |
| Hexagon, TriCore, PIC16 | table | yes | yes | yes | yes |
| CIL, JVM, Dalvik | native | | | | C#, Java |
| WebAssembly | native | | yes | | yes |
| Python `.pyc`, Lua/LuaJIT | native | | | | |

## Formats

- **PE:** PE32/PE32+, WOW64, Windows on ARM. PDB files are read by Plumb's own reader.
- **ELF:** 32/64-bit, both byte orders, relocatable objects with relocations applied, all PLT/GOT forms, DWARF 2â€“5. Separate debug files by build ID and `.gnu_debuglink`.
- **Mach-O:** thin and fat binaries, chained fixups.
- **.NET:** all metadata tables, IL bodies with exception clauses, generics.
- **Java/Android:** `.class`, `.jar`, DEX, multi-DEX APK, vdex/OAT.
- **WebAssembly:** MVP, SIMD, threads, tail calls, exceptions, GC, memory64, multi-memory, name section.
- **Apple:** dyld shared caches with mappings, images and exports; Objective-C methods, categories and selector refs on stripped binaries; Swift demangling.
- **Android:** APK manifest and native libraries, odex, OAT compiled methods named from vdex.
- **Games:** Unity IL2CPP methods named from `global-metadata.dat` v24 to v31, with C prototypes (typed `__this`, parameter names and types, `const MethodInfo* method`) and class structures with field offsets read from the binary's metadata registration; Unreal Engine GNames and GUObjectArray located and walked, also in dumps.
- **Firmware:** UEFI firmware volumes and TE images (with LZMA), U-Boot images, device trees and FIT, Intel HEX, S-records, raw images at any base, Cortex-M and AVR vector tables.
- **Kernels and drivers:** gzip and bzImage kernels with kallsyms, kernel module info, Windows driver dispatch routines and IOCTL codes.
- **DOS/Win16:** MZ with relocations, COM, MBR and FAT/NTFS boot sectors, NE, LE/LX. About 270 DOS and BIOS interrupt services are named.
- **Crash dumps:** Windows minidumps and Linux core files: exception record, per-thread call stacks, registers up to AVX-512, modules with symbols, handle counts.
- **IDA databases:** names, comments, prototypes, structures and function starts from `.i64`/`.idb`/`.i32`, verified against IDA's own exports.

![Windows driver with its dispatch routines and IOCTL codes decoded](docs/media/driver.png)

![Linux kernel module with its modinfo, kernel version and exported symbols](docs/media/kernel_module.png)

## Analysis

- Multithreaded recursive descent from the entry point, exports, TLS callbacks, `.pdata`, data code pointers and prologue scans.
- Cross-references for calls, jumps, reads, writes and pointers.
- Switch table recovery on all supported processors.
- C++ class recovery with vtables, virtual functions and base classes: from MSVC RTTI, from Itanium type info in GCC and Clang builds (including PIE files), and without RTTI from the vtable stores in constructors. Export as a C++ header.
- Binary diffing: functions of two builds are paired by identical bytes, names, structure, call-graph neighbours, address order and shape similarity; changed pairs open side by side in the Diff view.
- Library recognition: about 6,000 MSVC CRT/STL functions and 2,312 glibc/libstdc++ functions. Custom signature sets can be learned from any file with symbols.
- Go pclntab names; Itanium, MSVC and Rust demangling.
- C header parser with its own preprocessor: all of `windows.h` (311,640 lines) loads in about 0.4 s; layouts match MSVC and GCC on 43,436 checked sizes and offsets.
- Function queries, for example `functions where calls VirtualAlloc and size > 0x100 and not thunk`.
- Global search, XOR decoding, signature generation and search (IDA, x64dbg, code and byte formats), version comparison, and an x86 emulator for running single functions.

## Decompilers

- **C** for x86, x64, ARM64 and 16-bit x86, in Hex-Rays conventions (`__int64 __fastcall`, `_DWORD`, `a1`/`v1`), compared against IDA 8.3 on real binaries.
- Argument, variable and structure typing from prebuilt type libraries compiled from `windows.h`, from the Windows Driver Kit (`ntifs.h`, `fltKernel.h`, `wsk.h`) for kernel drivers, from the glibc and Linux kernel headers for x64, ARM64, ARM and RISC-V, from Android's bionic, and from Apple's open-source libSystem headers for macOS on x64 and ARM64. The library is picked from the binary's machine and loader; drivers are recognized by the native subsystem or imports from `ntoskrnl.exe`, `hal.dll` or `FLTMGR.SYS`. Typedef'd pointers such as `PIRP` resolve to their structures, so nested members read as `Irp->IoStatus.Status` and `Irp->Tail.Overlay.CurrentStackLocation`. See [type libraries](docs/decompiler/type-libraries.md).

![Driver initialization from beep.sys typed with the WDK library](docs/media/driver_types.png)
- System calls named at their call sites: Linux on x86, ARM, ARM64, RISC-V, MIPS (o32, n32, n64) and PowerPC; BSD, Darwin and Mach; Windows NT from `ntdll` and `win32u` stubs.
- Types found while decompiling a callee are carried to its callers.
- ARM64 through the same pipeline: AAPCS64, exclusive-access atomics, about 125 NEON operations as ACLE intrinsics.
- PowerPC 32- and 64-bit through the same pipeline: SysV, ELFv1 descriptors and ELFv2 local entry points, condition-register fields carried across blocks, PLT call stubs named after their imports.
- ARM32 and Thumb-2 through the same pipeline: AAPCS with VFP arguments, IT blocks and conditional instructions turned into `if`/`else`, conditional compares, exclusive loads and stores as `__ldrex`/`__strex`, literal pools and PC-relative addresses resolved. Relocatable objects get their ARM and Thumb branch, MOVW/MOVT and data relocations applied.

![Thumb-2 function decompiled to C](docs/media/arm32.png)

- RISC-V RV32 and RV64 through the same pipeline: the lifter works from the expanded 32-bit encodings, so compressed instructions need no separate handling; word operations, `auipc` pairs, F and D floating point, and `ecall` named from the Linux system call table. Objects get their RISC-V relocations applied, including `auipc`/`jalr` call pairs and compressed branches.

![RISC-V 64 function from glibc decompiled to C](docs/media/riscv.png)

- MIPS32 and MIPS64 (o32, n32, n64) through the same pipeline: delay slots run in the right order around branches, calls and returns; `$gp`-relative GOT loads resolve calls to their names, including GOT pointers spilled to the stack or kept in saved registers; `hi`/`lo`, FPU compares and `syscall` are named. System calls on ARM, MIPS, PowerPC and RISC-V share the Linux tables used by the analysis.

![MIPS32 big-endian function from glibc decompiled to C](docs/media/mips.png)

- Table-driven processors through a shared lifter: each processor adds a table that maps its mnemonics to operations, operand forms, widths and signedness, plus its argument, result, stack and saved registers. eBPF is the first: 32-bit ALU forms, sign-extending moves and loads, byte swaps, atomics as `_Interlocked*` calls, helper calls named from the kernel's helper list (`bpf_map_lookup_elem`, `bpf_trace_printk`, ...) and BPF-to-BPF calls. Objects get their BPF call and `lddw` relocations applied.

![eBPF program decompiled to C with its helper calls named](docs/media/ebpf.png)

- LoongArch64 through the same tables: three-operand ALU forms, `.w` operations sign-extended to 64 bits, `bstrpick` as zero-extension or masks, `ld`/`st`/`ldx`/`stx` with register or immediate offsets, compare-and-branch and branch-on-zero, `bl` and `jirl` calls, and stack frames through `$sp` and `$fp`.

![LoongArch64 loop decompiled to C](docs/media/loongarch.png)

- Nios II through the same tables: `offset(base)` memory operands, `cmp*` results as comparisons, `movhi` constants, `call`/`callr` with the r4-r7 argument registers and r2 results.

![Nios II function decompiled to C](docs/media/nios2.png)

- Xtensa through the same tables, with the windowed ABI: `call4`/`call8`/`call12` pass arguments and take the result in the rotated registers, `entry` sets up the frame, `l32r` literals resolve to constants, `extui`/`sext`/`addx` become shifts, masks and casts.

![Xtensa windowed call decompiled to C](docs/media/xtensa.png)

- MSP430 through the same tables, with a shared condition-flags model: `cmp`, `bit` and ALU results feed the following `jeq`/`jne`/`jc`/`jl`/`jge`/`jn`; source-first operand order; `@rN+` post-increment; memory destinations as read-modify-write; `push`/`pop` saved registers; `&addr` absolute operands.

![MSP430 function decompiled to C](docs/media/msp430.png)

- SuperH SH-2/SH-4 through the same tables: delay slots run before their branch, call or return; the T bit from `cmp/*`, `tst` and `dt` drives `bt`/`bf` and `movt`; `@-r15`/`@r15+` push and pop saved registers; `@(disp,rN)` and `@(r0,rN)` operands; PC-relative literal pools resolve to constants and call targets.

![SuperH loop with a delay slot decompiled to C](docs/media/superh.png)

- SPARC V8 through the same tables: register windows (`save` moves arguments to `%i0`-`%i5`, `restore` in the return delay slot writes the caller's result), delay slots and annulled branches, `%icc` from `cmp`, `tst` and the `cc` ALU forms, `sethi`/`or` constants.

![SPARC call through register windows decompiled to C](docs/media/sparc.png)

- 68000-68040 through the same tables: stack-passed arguments (pushes before `bsr`/`jsr` become call arguments, `(4,sp)` and `(8,a6)` become parameters), `link`/`unlk` frames, `movem` and single-register saves, `lea`/`pea`, `(an)+` and `-(an)` addressing, and condition codes set by `move`, `tst`, `cmp` and arithmetic.

![68k loop with a link frame decompiled to C](docs/media/m68k.png)

- s390x through the same tables: `stmg`/`lmg` register saves, `D(X,B)` operands, signed and logical compares (`cgr`/`clgr`) feeding `jh`/`jl`/`je`, compare-and-branch (`cgrj*`, `cgij`) with mask conditions, condition codes from arithmetic and `ltgr`, `brasl`/`basr` calls and 32-bit operations sign-extended into 64-bit registers.

![s390x loop decompiled to C](docs/media/s390x.png)

- ARCv2 through the same tables: 32-bit and `_s` compact forms, `[reg, offset]` and `[reg, reg]` operands, flags from `cmp`, `tst` and `.f` ALU forms feeding `beq`/`bgt`/`bhi` and the `_s` branches, `brCC` compare-and-branch, `push_s`/`pop_s` saves, `bl`/`jl` calls and `j_s [%blink]` returns.

![ARCv2 loop decompiled to C](docs/media/arc.png)

- V850 through the same tables: source-first operands, `disp[reg]` memory, `movhi`/`movea` constants, condition codes from `cmp`, `tst` and arithmetic feeding `be`/`bgt`/`bh`, `jarl` calls and `jmp [lp]` returns.

![V850 call decompiled to C](docs/media/v850.png)

- M32R through the same tables: `@-sp`/`@sp+` pushes and pops, `@(disp, reg)` memory, the condition bit from `cmp`/`cmpu` feeding `bc`/`bnc`, compare-and-branch and branch-on-zero forms, `seth`/`or3` constants.
- SPARC V9 through the same tables: 64-bit `ldx`/`stx`, `sllx`/`mulx`, `brz`/`brnz`/`brgz` register branches.
- ColdFire ISA A, B and C through the 68k tables.
- AVR through the same tables: arguments in r24, r22, r20 and r18, `X`/`Y`/`Z` pointers with post-increment, pre-decrement and `Y+q` displacements, `cp`/`cpi` flags, `sbrc`/`sbrs`/`cpse` skips, `lds`/`sts` absolute memory.
- TriCore through the same tables: data arguments in d4-d7 and pointer arguments in a4-a7, `[aN]off`, `[aN+]off` and `[+aN]off` addressing, compare-and-jump forms, `movh.a` addresses and the upper context saved by `call`.
- PIC16 through the same tables: `f, w` and `f, f` destinations turned into register or memory writes, `decfsz`/`incfsz` and `btfsc`/`btfss` skips, `bsf`/`bcf` bit masks, W as argument and result.
- 8051 through the same tables, with the Keil register convention (r7, r5, r3): direct, `@ri` and `@dptr` memory, `subb` and `cjne` compares, `djnz` loops, `jz`/`jnz` on the accumulator.
- 6502, 65C02 and 65816 through the same tables: A and X arguments, zero-page and indexed `addr,x` operands, `cmp`/`cpx`/`cpy` and load flags feeding `bne`/`bcs`/`bmi`.
- Z80 and SM83 (Game Boy) through the same tables: `(ix+d)`, `(hl)`, `[hl+]` and `[hl-]` operands, `jr cc`/`jp cc` conditions, `djnz` and `dec`/`jr nz` loops, `xor a` as zero, 16-bit register pairs.
- Hexagon through the same tables: `rD = op(...)` assignments, `memw(rS+#off)` loads and stores, `p0 = cmp.gt(...)` predicates feeding `if (p0) jump`, and `allocframe`/`dealloc_return` frames.

| | |
| --- | --- |
| ![SPARC V9 loop decompiled to C](docs/media/sparcv9.png) | ![ColdFire loop decompiled to C](docs/media/coldfire.png) |
| ![AVR loop decompiled to C](docs/media/avr.png) | ![TriCore loop decompiled to C](docs/media/tricore.png) |
| ![PIC16 loop decompiled to C](docs/media/pic16.png) | ![8051 loop decompiled to C](docs/media/i8051.png) |
| ![6502 loop decompiled to C](docs/media/m6502.png) | ![Z80 loop decompiled to C](docs/media/z80.png) |
| ![SM83 loop decompiled to C](docs/media/sm83.png) | ![Hexagon loop decompiled to C](docs/media/hexagon_c.png) |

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

- Update-proof pointers: Anchor ties a pointer path to the code that walks it. Plumb finds the instructions that load the base and read each offset, keeps their bytes with the displacements wildcarded, and saves them with the entry. Open a new build of the program and `pointers update` (or `pointers import <file>` with a file written by `pointers export <file>`) finds that code again and reports the new base and offsets: `player_health : base 0x7DD10 to 0x7F4A0, offset 1 0x8 to 0x34`. Up to three pieces of code are kept per path and must agree; paths whose code is gone or matches twice are reported as broken or ambiguous and left alone.

![Gauge after a scan, with two results in the address list](docs/media/gauge.png)

![A pointer path to a player's health updated from one build to the next](docs/media/pointers.png)

## Fitting

Class reconstruction over live memory (Ctrl+5), in the style of ReClass.

- Field types: hex 8â€“64, signed and unsigned integers, bool, float, double, Vector2/3/4, 3Ã—3 and 4Ã—4 matrices, inline ASCII and UTF-16, `char*`, `wchar_t*`, class pointers, nested classes, arrays of any type or class, vtables and function pointers.
- Class addresses are expressions: `game.exe+1A2B0`, `[game.exe+10]+18`, nested dereferences.
- Retype keeps the layout: smaller types leave hex padding, larger types absorb the following fields.
- Reordering by drag or Ctrl+Up/Down, insertion and removal of fields.
- Pointers, nested classes, arrays and vtables expand inline. Following an untyped pointer creates a new class at the target and guesses its fields.
- Type guessing from memory: vtables, function and data pointers, string pointers, inline text, floats, doubles and integers.
- Live values with change highlighting; vtable entries named from the symbol table.
- Any pointer to a C++ object in the live process is named by its class and first base, read from MSVC RTTI or Itanium type info in whatever module owns it, or matched against classes recovered without RTTI.
- Export as a C header (with nested-class ordering and size assertions) or directly into the decompiler's structure types.

![Fitting with guessed fields over a live module header](docs/media/fitting.png)

## Process

Process information (Ctrl+7) for any running process or the one under the debugger: processes with icons, paths and architecture; threads with state, start address, TEB and stack; modules with versions and paths; the memory map with protections and owners; handles; heaps; the environment and command line.

![Modules of a running process](docs/media/process.png)

## Debugger

- Start (F9), step into (F7), step over (F8), step out (Shift+F8), run to cursor (F4), pause (F12), stop (Ctrl+F2).
- Windows processes and DLLs (x64 and WOW64) and Linux processes through Plumb's own ptrace implementation.
- GDB remote protocol: any `host:port` in Attach (Ctrl+Alt+P). Register layouts are read from the server, covering x86, x86-64, ARM64, ARM, RISC-V, MIPS and PowerPC; tested against `gdbserver` on x86-64 and QEMU user mode for ARM64, ARM, RISC-V, MIPS and PowerPC.
- Software breakpoints by address, name or `module+offset`, with conditions and log messages; four hardware breakpoints and watchpoints; coverage runs.
- Per-exception rules: break, break when unhandled, pass or handle.
- Registers, flags, SSE and AVX lanes, all editable while paused; unwound call stack with symbols; run trace to a file.
- Source view: when the program crashes, the Debugger opens on the source line, read from the PDB of whichever module faulted, the executable or a DLL, or from DWARF on ELF.

![Crash inside a DLL shown at its source line](docs/media/debugger_source.png)

### Linux

- Registers from `PTRACE_GETREGS` and the XSAVE area: general registers, flags, MXCSR and all sixteen YMM registers with their float lanes. Any of them can be edited while paused and the change is written back before the thread resumes.
- Call stacks unwound through `.eh_frame` in the executable and every loaded library, with frames named from the symbol table (`libc.so.6!__libc_start_main+8B`).
- Signal rules per signal number: break, second chance (stop only when the program has no handler), pass, or handle (swallow). Unlisted signals can be added by number.
- Source tab and C view from DWARF line tables, with breakpoints set or cleared from the line gutter.
- Run trace: single-steps the paused thread and writes one line per instruction with the registers it changed, stopping at a breakpoint, at a signal set to Break or after the step count.
- Register values are labelled with the mapping they point into: the module and symbol, `stack`, `heap`, the file of a mapped library or `anonymous`.

| | |
| --- | --- |
| ![Linux registers with YMM lanes](docs/media/linux_registers.png) | ![Linux call stack unwound into libc](docs/media/linux_stack.png) |
| ![Linux signal rules](docs/media/linux_signals.png) | ![DWARF source with the current line](docs/media/linux_source.png) |
| ![C view with a gutter breakpoint](docs/media/linux_cview.png) | ![Run trace settings](docs/media/linux_trace.png) |

## Tap

Tap (Ctrl+Alt+T, Debug menu) answers "what touches this address" for a program running under the debugger on Windows. Pick an entry in Gauge's address list, a result, or a field in Fitting and press W (or the What writes this button); Tap puts one of the four hardware breakpoints on it and keeps the program running.

- Every access is recorded without stopping: the instruction that did it, found by decoding the bytes before the trap and checking the address it computes against the watched one, with its write and read counts, the value at the last hit, the thread and the disassembly. Hits are marked verified when the instruction's address matches, and inferred when a load overwrote its own base register.
- Rows are named from the PDB or symbols (`entities::player::take_damage+1`), sorted by hit count, and Enter or a double-click opens the instruction in the listing or C view.
- Selecting a row shows all sixteen general registers and the flags as they were at that instruction's last hit.
- Include reads also catches loads and compares; with it off only writes are shown.
- Sizes of 1, 2, 4 and 8 bytes are watched; an unaligned address is narrowed to the largest aligned size.

![Tap listing every instruction that touches a player's health](docs/media/tap.png)

The Snapshots tab finds fields by what changes. Select a Fitting class instance (or a Gauge address list entry), press Take snapshot, do something in the program, and take another; the list shows every field that changed between two snapshots on the timeline, with its old and new value and change, a suggested type and a suggested name.

- Types come from how the field moved across the whole range: floats that grow or shrink, 8-byte values that look like pointers and move, a few flipping bits as flags, and integers that only count up or down (`count_down_8`, `count_up_10`, `float_18`, `flags_20`, `pointer_28`), each with a short hint such as "counts down, like health, ammo or a timer".
- Click a snapshot to make it the start and Shift+click for the end; the default is the last two.
- Apply to Fitting retypes and names those fields in the Fitting class the snapshots came from, as one undo step.

![Snapshots showing health, mana, gold and a position changing](docs/media/snapshots.png)

The Trace tab logs every call to chosen functions without writing code. Put the disassembly cursor inside a function, press Trace the cursor function, and let the program run; each call is logged with its arguments and return value, newest first, and the function list shows a call count for each.

- Arguments are formatted from the function's prototype when Plumb has one (pointers in hex, integers in decimal, up to the four register arguments) and fall back to RCX, RDX, R8 and R9 otherwise.
- Calls are caught by an entry breakpoint that never stops the program and a temporary one at the return address that reads RAX, so the log keeps up with a running game.
- `trace if <condition>` limits the picked function to calls where the condition holds (for example `trace if r8 > 5`), `trace args <format>` replaces its argument format with tokens such as `hp={rdx:d}`, and `trace add`, `trace remove` and `trace clear` do the rest from the command bar. Sixteen functions can be traced at once and the last 4,000 calls are kept.

![Trace logging calls to a damage function and a gold function](docs/media/trace.png)

The Call tab runs a function inside the paused program and shows what it returned. Put the cursor in a function, choose Use the cursor function, type the arguments and press Call, or use `call <function> [thread <id>] <arguments>` in the command bar (`.` means the cursor function).

- Arguments are typed from the function's prototype when there is one: hex and decimal numbers for integers and pointers (`this` is simply the first argument), decimal numbers for `float` and `double` parameters, and `"text"` or `L"text"` for strings, which are placed in the program's memory for the call and freed afterwards. Without a prototype everything is passed as a plain number.
- The call runs on the thread that is stopped, or on the thread named after `thread`. Every other thread stays frozen until the function returns, then the original registers are put back, so the program carries on exactly where it was.
- The return value is shown in hex and decimal, or as a number for `float` and `double` results. If the function raises an unhandled exception the call is reported as crashed with the exception and address, the registers are restored and the program is left running; Cancel gives up on a call that does not return.

![Call running a gold function twice and showing what it returned](docs/media/call.png)

The Patches tab changes the code of the running program and lets you switch each change on and off. Put the disassembly cursor on an instruction and choose NOP (the whole instruction under the cursor, or the number of bytes typed in the field), Jump (to the address or name in the field), Inject or Bytes. The program has to be paused to apply or toggle a patch.

- Inject assembles the instructions in the field (separated by semicolons) into a cave allocated within 2 GB of the code and puts a 5-byte jump at the cursor. The instructions the jump covers are copied into the cave after the snippet and the cave jumps back; they cannot be moved when they are relative or branch, so Replace lets the snippet stand in for them instead.
- Toggle (or a double click) puts the original bytes back and applies the patch again later, reusing the same cave. Original bytes are remembered, and a patch is refused when the code there is not what it was made for.
- Save set and Load set keep patches in a text file next to the program (`patches save <file>` and `patches load <file>` choose another one). Patches are stored by offset, so they apply to the next run or to another build with the same code, and Apply enabled puts the enabled ones back after a restart.

![Patches listing an injection and a NOP applied to the running program](docs/media/patches.png)

## Wire

Wire (Ctrl+0, Debug menu) records the network traffic of the program under the debugger. Press Capture, then start or attach.

- Hooks send, recv, sendto, recvfrom, WSASend, WSARecv, SSL_write and SSL_read (exported from an OpenSSL DLL or named in the open file), and EncryptMessage and DecryptMessage, so TLS traffic made through SChannel shows up as plaintext.
- Each packet has its direction, socket, size and time, the bytes in hex and ASCII, and the call stack. Frames show the module and function, the nearest export inside system DLLs, and the source line from the PDB or DWARF. Double-click a frame or a packet to open its code.
- Decoders: protobuf without a .proto file, MessagePack, CBOR, BSON, length-prefixed framing, HTTP/1.1 (chunked and gzip bodies) and WebSocket frames (unmasked, permessage-deflate). Protobuf descriptors embedded in the open file are rebuilt into .proto text and used to name fields and enum values.
- If a run trace (Debugger) covers the code that built a packet, each byte shows which instruction last wrote it.
- Filter by words such as `out`, `recv`, `size>100`, `socket:1A4`, a format name or any text in the payload.
- Save keeps the capture next to the binary; Compare with saved lines up the current capture against it and marks packets that changed or appear on only one side. Export writes text or JSON.
- Resend sends a packet again from inside the process. Click a byte to edit it in place, then Resend edited.
- On Linux the ptrace debugger records write, read, sendto, recvfrom, sendmsg and recvmsg on sockets at the system call, plus SSL_write and SSL_read by symbol, and resends through sendto at the program's next system call.

![Wire with a protobuf packet decoded through its recovered schema](docs/media/wire.png)

![Wire comparing two runs](docs/media/wire_compare.png)

The Protocol tab in Tap works out how a game's messages are built from a Wire capture. Analyze sent (or Analyze received) splits each connection's stream into length-prefixed frames, then looks at the first eight bytes of every message for a length field (a value equal to the message size), a sequence field (a value that goes up by one from message to message) and an opcode field (a small set of values that goes with a stable message size).

- Messages are grouped by opcode, with the number of messages, the size range and the code that sent them: the function that called send and the function that called that, down to the call site, so every type points at the line that builds it. Double-click a type or press Show the sending code to open it.
- Replay connects to the server typed as host:port, sends a message of the chosen type with a fresh sequence number and shows what comes back. Flip a byte changes one payload byte, Bad length makes the frame claim more bytes than it has and Other opcode swaps in an opcode of its own, which shows how the server reacts to each.
- Fields that are encrypted or compressed will not look like this; the analysis works on the plaintext the process hands to send, or to SSL_write and EncryptMessage.

![Protocol listing the three message types of a game and the replies from its server](docs/media/protocol.png)

The Decrypt tab recovers the keys of an encrypted game connection from the running process and decrypts the Wire capture with them. Capture the traffic, then press Find keys while the program runs (it pauses the program for a moment, reads its writable memory and resumes it).

- Every window of memory that looks like a key (8, 16 or 32 bytes with enough different byte values) is tried against the captured messages as AES-128/256-GCM (the tag must verify), AES-CBC (the padding and the plaintext must make sense), ChaCha20-Poly1305 (the tag must verify), RC4 and a rolling XOR. The ciphers are written out in the source, so nothing is handed to the system. A key that fits is checked against every other message of the stream, so one pause is enough for all earlier and later messages of that key.
- Nonces and IVs are read from the messages themselves (12 or 16 bytes in front of the ciphertext, a 16-byte tag at the end for the AEAD modes), and the rolling XOR and RC4 positions follow the stream from the message where the key starts.
- Key rotation is followed in two ways. When the next key is a SHA-256 hash of the previous key and a counter, it is derived for the following messages without pausing again. Otherwise, with Decrypt as it arrives turned on, the program is paused again whenever three messages in a row cannot be decrypted, and memory is searched for the new key.
- Find the routine lists code in the open file that looks like encryption: ChaCha20, AES, SHA and MD5 constants, a pair of 256-step loops like an RC4 key schedule, and the functions that call the system crypto API (`BCryptEncrypt`, `BCryptGenerateSymmetricKey` and friends), each with the function it sits in.
- Decrypted messages feed straight back into Protocol, so the length, opcode and sequence fields of an encrypted game are found the same way as for a plain one.
- Traffic that goes through TLS is already plaintext in Wire when the program uses SChannel (`EncryptMessage`, `DecryptMessage`) or OpenSSL (`SSL_write`, `SSL_read`).

![Decrypt showing the keys recovered from a game that rotates its AES-GCM key every six messages, and its decrypted messages](docs/media/decrypt.png)

## Plugins

Tools that are not reverse engineering are plugins. The Plugins tab (Plugins > Plugins, or the puzzle button on the start screen) lists them, loads and unloads them, and shows their commands. A loaded plugin adds its tab, its commands to the Plugins menu with their shortcuts, and a start-screen button. Plumb remembers which plugins are loaded. Four plugins ship with Plumb: the VPK Browser, the Particle Editor, the Model Editor and the Material Editor.

- On Windows each plugin is a DLL in the `plugins` folder next to Plumb.exe that exports `plumb_plugin`. Plumb finds them at start, and they share nothing with the executable except the API. The Linux build compiles them in.
- A plugin implements `plugin::tool` from `src/plugins/api/api.h` and reaches Plumb only through `plugin::host`. That covers drawing, widgets (buttons, fields with focus, chips, lists, scrollbars, tooltips), input state, the 3D scene and particle pipeline, a shared picture slot with a stamp that tells a plugin when another one replaced its image, reading back the rendered 3D scene, file-open requests, the log, recent files and command-line arguments. The API version is 5; plugins built for another version are not loaded.
- Plugins can publish services to each other by name. The VPK Browser publishes its open archive (find, extract, read textures), and the Particle Editor uses it to load game systems. The Particle Editor publishes "open this system", which adds an edit button to the VPK Browser's particle view; the Model Editor and Material Editor do the same for models and materials.
- `src/plugins/kit` has a base class with the usual helpers (IDs, ink, widgets, input mirrored each frame), so a tool reads like the rest of Plumb.
- Plugins take part in headless runs: capture scripts load them with `plugin load <id>` and send them their own script commands, their self-tests run under `--self-test`, and their harness modes (`--particle-roundtrip`, `--particle-schema` and the archive tests) run when their arguments are given.
![Plugins tab with the VPK Browser and Particle Editor loaded](docs/media/plugins.png)

## VPK Browser

The VPK Browser plugin (load it under Plugins, then Ctrl+Alt+V or its button on the start screen) opens game archives and lets you browse, inspect and export what is inside. Open an archive with the folder button or by typing its path, and several archives can be open at once in tabs. Files are a folder tree with folders first; click the File, Type or Size header to sort, and click it again to reverse. The name filter takes wildcards, and the type buttons narrow the list. Export file and Export all write into the folder typed in the field (the folder has to exist, and paths inside the archive are flattened with underscores).

- Source VPK (version 1 and 2, which covers Source 2 games such as Counter-Strike 2). The directory file and its numbered `_000.vpk` parts are memory-mapped rather than loaded, so archives of tens of gigabytes open at once. Files whose part is not on disk are flagged as missing, and the archive can be checked against its CRC32 and MD5 chunk hashes. Nested VPKs open in a new tab. This was tested against the real Counter-Strike 2 `pak01_dir.vpk`.
- Any compiled Source 2 resource (`_c`) can be inspected. The inspector lists its blocks with offsets and sizes, shows KeyValues3 (versions 3, 4 and 5, including binary blobs) as a tree or as text, and shows the referenced files as links that open them. It also finds which files refer to the current one and gives a hex view of each block.
- `.vtex_c` textures decode BC1, BC3, BC4, BC5, BC6H, BC7, ETC2 and EAC, plain 8- and 16-bit and float formats, YCoCg and hemi-octahedral normals. A texture view has pickers for mip level, cube face and slice, toggles for the RGBA channels, exposure for HDR, zoom and pan, and PNG or EXR export, all with Plumb's own encoders.
- `.vmdl_c` models draw every mesh with its textures, LODs, body groups and material groups, including models that keep their buffers in the older VBIB layout and models with more than 64 resource blocks. The skeleton can be shown as an overlay, and animations from the model's animation group play with a timeline, speed control and frame stepping. On a weapon, the skins named in `items_game.txt` are listed with their real names and rarities, including newer skins stored as composite materials (`.vcompmat_c`), which use their albedo texture. `--weapons-test <pak01_dir.vpk> --weapons-out <report>` loads every weapon model in the item catalog and resolves and decodes every skin for it: all 71 weapon models and all 1,456 skins pass (3 of them are solid colors with no pattern texture). `docs/captures/weapon-skins.txt` captures a few of them. Lit models use physically based shading. The material's normal map (including Source 2's hemi-octahedral normals), roughness and metalness map and ambient occlusion map are read from its parameters. Lighting is a key and a fill light plus sky lighting for ambient and reflections, with ACES tone mapping and 4Ã— MSAA. The key light casts soft shadows from a 2048 shadow map, which can be turned off. Camera positions can be saved as views and jumped back to. Painted skins keep the weapon's normal and roughness detail. The View section of the model options switches between lit, albedo, normals, UV, clay, wireframe, overdraw, roughness and metalness rendering, and sets the field of view. The fly button turns the orbit camera into a free camera: drag to look, WASD to move, Q and E for down and up, and Shift to go faster. Scrolling changes the fly speed.
- `.vpcf_c` particle systems play in the viewer. Emitters, initializers, operators and renderers are read into a CPU simulation, and child systems start with their delays.
  - The simulation handles instant, continuous and maintain emitters. Particles start in spheres, boxes and rings with random lifetime, radius, alpha, color, rotation, sequence, velocity and trail length, plus float and vector inputs: literals, random ranges, noise, and remaps of age, speed, particle number, particle attributes and vector components, control points and detail level.
  - Operators cover movement with gravity and drag, decay, the fade variants, radius and color interpolation, spin, oscillation, scalar lerps and ramps, set float and vector, and velocity limits.
  - Sprites (with texture sheet animation), trails and ropes draw with alpha, additive or modulate blending, depth-tested against the scene. Sprites follow every orientation type: screen, screen Z, world Z, particle normal and screen-aligned to the normal. Trails use their length scale, length fade-in, radius taper and tail color and alpha. Ropes are tessellated into a Catmull-Rom spline, and their textures tile and scroll along the rope in world units. Texture controls can flip U and V.
  - A panel lists every module, marks the ones that are not simulated, and lists the renderers with their textures and the child systems. Play, pause, restart and speed sit on the toolbar.
  - Across all 2,490 Counter-Strike 2 particle systems, every module use, pre-emission operators included, is simulated. Textures in parts that are not on disk draw as soft round sprites.
- Models export to glTF 2.0 as a single `.glb`, written by Plumb itself. The export holds the visible parts of the current LOD and body groups, the materials with base color, normal and metallic-roughness textures as PNG, the skeleton with inverse bind matrices and skin weights, and every animation clip as translation and rotation channels.
- `.vmat_c` materials list the shader, every parameter and the textures, which open when clicked.
- `.vsnd_c` sounds decode MP3 (MPEG-1, 2 and 2.5 Layer III, with Plumb's own decoder), 16- and 8-bit PCM and MS ADPCM. The sound view draws one waveform per channel and has play, pause, loop, a timer, click-to-seek and WAV export. On real Counter-Strike 2 sounds, the decoded MP3 audio matches the Windows decoder to within about 90 dB.
- Panorama files show their source. Scripts (`.vjs_c`) and TypeScript (`.vts_c`) show as written, style sheets (`.vcss_c`) are laid out one rule per line, and SVGs (`.vsvg_c`) show as XML. Compiled layouts (`.vxml_c`) are rebuilt as XML from their layout tree.
- Data files whose content is KeyValues3 show as KV3 text that can be exported as `.kv3`. That covers `.vdata_c`, `.vsndevts_c`, `.vpost_c`, `.vsmart_c`, `.vmix_c`, `.vdsp_c`, `.vnmskel_c`, `.vnmgraph_c`, `.vcompmat_c`, `.vsnap_c` and other types without a viewer of their own. Plain text files show the same way, with line numbers and an option to wrap long lines.
- Unreal .pak (version 3 and 4, stored and zlib-compressed entries) and IoStore (`.utoc` with its `.ucas`, stored and zlib blocks). IoStore chunks are shown by chunk id because the directory index is not read, and newer pak versions with a path-hash index are not read. Oodle and other compression is reported as unreadable rather than guessed.
- Unity bundles (UnityFS, uncompressed and LZ4 blocks) and Unity assets files (serialized file versions 17 to 21): bundle nodes and the objects inside, TextAssets as text and Texture2D, Mesh and AudioClip objects as their raw bytes. LZMA bundles are not read and the Texture2D, Mesh and AudioClip objects are not decoded.
- Previews: text, PNG, TGA, DDS (DXT1, DXT3, DXT5 and 32-bit), VTF (DXT1, DXT5 and plain formats) as pictures, WAV as a waveform with its format and length, OBJ and STL as a wireframe you turn by dragging it, and a hex dump for everything else.

![Assets showing the files of a Source VPK with a texture previewed](docs/media/assets.png)

![VPK Browser playing a Counter-Strike 2 announcement, one waveform per channel](docs/media/vpk-sound.png)

![VPK Browser showing a compiled Panorama layout rebuilt as XML](docs/media/vpk-source.png)

![VPK Browser drawing the Counter-Strike 2 FBI agent in wireframe, with the view options open](docs/media/vpk-model-modes.png)

![VPK Browser rendering the AWP Dragon Lore with normal, roughness and metalness maps](docs/media/vpk-pbr.png)

![VPK Browser playing a Counter-Strike 2 explosion dust particle system with its modules listed](docs/media/vpk-particles.png)

## Particle Editor

A plugin (load it under Plugins, then Ctrl+Alt+K) for building and editing Source 2 particle effects. It can open any CS2 particle system, edit it, give it new or imported children, preview it with control points and a timeline, and save it as `.vpcf` and `.vpcf_c` files that reload identically.

![Counter-Strike 2 HE grenade explosion rendered by the Particle Editor and exported as an animated PNG](docs/media/particle-clip.png)

[docs/particles](docs/particles/README.md) walks through setup, the window, editing, saving, keys and the headless gates.

- An effect is a root system plus its child systems. New opens a start page of templates. The pencil button in the VPK Browser's particle view opens that game system as an effect, with its children loaded as linked (read-only) systems.
- Systems are held as editable KeyValues3 trees. Loading a system and writing it back without edits gives the same KV3 as the original for all 2,490 Counter-Strike 2 systems.
- The tree lists the systems and, for the selected one, its pre-emission operators, emitters, initializers, operators, renderers and children, each with a category icon. Modules the preview does not simulate are dimmed.
- A module schema covers all 183 classes used by the 2,490 Counter-Strike 2 systems, with 1,238 typed parameters. It is generated from those files with `--particle-schema <pak01_dir.vpk> --particle-out assets/particles/schema.txt` and embedded in the binary. Each class has a readable name, a category, help text, typed fields with their observed values and ranges, and enum options.
- The inspector shows readable field names (hover for the raw key), enum dropdowns, color swatches, and number fields that can be dragged (Shift for fine, Ctrl for coarse). Double-clicking a number lets you type a value or a sum such as `2*60` or `(1+2)/4`. Float and vector inputs show only the fields their type and map type use. Fields a module leaves at the game's default are listed under "Not set", and clicking one adds it. Unknown keys stay editable as raw values.
- A dot marks every field that differs from its default; clicking the dot resets it in place. The settings every module shares (strength, fades, time offsets, end cap, notes) sit in a closed Advanced group.
- Clicking a color swatch opens an inline picker with a saturation and value square, a hue strip, and a hex field.
- Curve inputs (`m_Curve`) get an inline curve editor: drag keys, double-click to add one, remove the selected key, or start from Linear, Ease, In, Out or Pulse. Spline tangents are recomputed as keys move, and the domain is kept in the game's layout. The preview now evaluates curve, multiply and remap inputs.
- Gradients (`m_Gradient`) get a stop bar: drag stops along it, double-click to add a stop with the color under it, and edit the picked stop's position and color.
- Texture fields open a picker that searches every texture in the open archive, with particle folders listed first. It shows a thumbnail, the texture's size and its sprite sheet sequence and frame counts, and says so when the texture's archive part is not on disk.
- The tree has a System settings row, the five module sections and the children. Each system row shows its live particle count, a warning when it has no emitter or renderer, and buttons to hide it from the preview or show it alone (solo). Module rows show warnings (not simulated, no texture), the particle count on renderers, and an enable switch that writes `m_bDisableOperator`. Modules also have mute and solo buttons that only affect the preview and leave the file untouched.
- Modules can be moved (Alt+Up and Alt+Down, the arrows above the inspector, or by dragging within a section), duplicated (Ctrl+D), copied and pasted into any system (Ctrl+C, Ctrl+V), disabled and deleted (Del). Each is one undo step.
- Child rows show their delay and end cap. Selecting one edits its entry (system, delay, end cap, disable, detail level), and the arrow opens the child system. The plus on Children adds a new child system made from the starter sprite emitter. Deleting the last reference to a child system removes that system, and undo brings it back. Control points reach children through the Set Per Child Control Point modules.
- New (Ctrl+N) opens a start page of templates, each with a live thumbnail: sprite starter, smoke, sparks (trails), tracer, trail (behind a swaying control point), rope (behind an orbiting control point), an explosion (a flash with sparks, embers and smoke child systems), a dust burst, embers, a muzzle flash with sparks, a repeating water splash with a ripple, a magic ring, and rain whose drops splash and ripple where they hit the floor. A self-test checks that all 13 templates make particles.
- The library has one-click presets (gravity, drag, fade in and out, grow, warm colours, spin). "Save selected" adds the selected module with all its settings as your own preset, kept in `particle-presets.kv3` in the settings folder; Shift+click deletes one. In an open colour picker, "Pick from the preview" takes the colour of the particle you click in the viewport. The Checks pane (warning icon) lists every warning in every system; clicking one selects it and jumps to the field it is about (a missing texture opens and highlights Textures Input; a system with no emitter or renderer opens the library filtered to those). While typing a number, Tab and Shift+Tab commit it and move to the next or previous field. The same pane lists the keyboard shortcuts: Space, Home, comma and period, F, Ctrl+N, Ctrl+I, Ctrl+L and Ctrl+S, alongside the editing keys.
- A/B (swap icon) stores the effect as A, then switches the preview between A and your current edits at the same moment on the timeline. Shift-click forgets A.
- While there are unsaved edits, the effect is autosaved every minute to `%APPDATA%\Plumb\particle-autosave`, and the start page offers to recover it. Headless runs never autosave.
- The game particle browser (toolbar import icon) lists every `.vpcf_c` in the open archive as animated thumbnails, each from a small live simulation of the system and its children. Search matches names, or with Contents on, every string inside a system (classes, textures, child systems). The index builds in the background once and is cached in the settings folder; it is used again until the archive's list of particle files changes. A line under the grid shows the picked system's module, child and live particle counts. Systems whose archive part is not on disk are listed last. A picked system can be opened as a new effect (every child forked into the effect's folder, as one undo step), linked as a child (it stays a read-only game path), forked as a child (it and all its children are copied into the effect's folder and their child references rewritten), or have its modules merged into the selected system. A merge flags its conflicts under the grid: two sets of emitters, stacked renderers or different max particles. In the save pane, Self-contained forks every linked game system before writing, so the folder or VPK holds every system the effect needs. Game files are never written.
- A linked child has a Fork to edit button that copies it and its children into the effect's folder and points every reference at the copy. A new effect with a forked CS2 explosion and an edit, saved and reopened from `.vpcf` and from `.vpcf_c`, reloads with all 12 systems identical.
- The module library (toolbar book icon) lists every class grouped by purpose, with search across names and help. Enter, double-click or dragging a row into the tree adds the module to the selected system.
- Save (toolbar arrow) writes every system that is not a linked game file as KeyValues3 text (`.vpcf`) and as a compiled resource (`.vpcf_c`) into a folder, keeping the game paths, or packs them into one VPK. Linked game systems stay as game paths and are not written. The text writer prints reals in their shortest form that reads back exactly, and keeps value flags such as `resource_name:`. The compiled file is written by Plumb's own KV3 v4 encoder with its own LZ4 compressor, and keeps the original resource's other blocks when the system came from the game. The value types of game files (int8 to uint64, float or double, typed arrays) are kept.
- Every one of the 2,490 CS2 systems reloads identically after saving to `.vpcf_c` and after saving to `.vpcf` (`--particle-roundtrip <pak01_dir.vpk> --particle-out <report>`). The open button loads `.vpcf` and `.vpcf_c` files from disk, with child systems found next to them or in the open archive. The save pane lists the changes in the selected system against the file it came from.
- The timeline under the preview (stopwatch button) has play, pause, frame steps, 0.05x to 4x speed and a ruler to scrub. Shift-dragging the ruler sets a loop range with handles. Each system has a lane showing its start delay, its emitters (bursts as ticks, continuous emission as bars) and its live particle count. A child's lane has a handle at its start; dragging it writes the child's `m_flDelay` in its parent, in 0.01 s steps and with undo. Onion skin draws earlier frames faded. Scrubbing replays the effect from the start with a fixed step, so the same time always shows the same particles.
- The preview uses the theme's background. The moon button cycles it through dark (for additive effects), mid grey and light. The Grid chip shows the size of one grid cell in game units. The Stand-in chip puts an AK-47, AWP or knife from the archive at the picked control point to judge scale.
- The save pane exports the timeline, or the loop range when one is set, at 640Ã—360 and 30 frames per second, without the grid and gizmos. The output is either numbered PNG files or an MP4. Plumb writes the MP4 itself: Constrained Baseline H.264 inside its own MP4 container. It has its own encoder, with Intra 16x16 and full-pel motion-compensated P frames, CAVLC, and a key frame every 60 frames at QP 22. A self-test decodes every frame with an independent decoder and matches the encoder's reconstruction bit for bit. A 720p frame costs about 47 KB as a key frame and 7 KB as a P frame, where the old uncompressed macroblocks cost 1.4 MB.
- Every edit goes into an undo history (Ctrl+Z, Ctrl+Y or Ctrl+Shift+Z, and a history list to jump to any state). Dragging one field is one step. Field edits rebuild the preview without restarting it; adding or removing child systems restarts it.
- `--particle-edit <script> --particle-out <report> --particle-archive <pak01_dir.vpk> --particle-work <folder>` runs an edit script headless. Each line is either a capture-script word (`edititem`, `editset KEY value`, `editchild`, `editimport`, `editimportfork`, `editforklinked`, `editmotion`, `editendcap`, `editseek`, `editsave`, `editopenfile`, `editcompare` and the rest), `archive <path>`, `open <entry>`, or a check (`check systems N`, `check particles N`, `check history N`, `check file <path>`, `check note <text>`, `check reloaded`). `@archive` and `@out` expand to the archive and work folder. `docs/particles/edit-full.txt` covers the whole flow: it opens the CS2 grenade explosion, edits it, adds a new child, forks a game system and a linked child, plays it with an orbiting control point and an end cap, then saves and reloads it from `.vpcf` and from `.vpcf_c`. All 12 checks pass.
- `--particle-edit-all <pak01_dir.vpk> --particle-out <report> --particle-work <folder>` runs the same flow on every particle system in the archive. Each one is opened with its children, edited, given a new child system, played with a moving control point and stepped on the timeline, saved as `.vpcf` and `.vpcf_c`, and reopened from both. All 2,490 Counter-Strike 2 systems pass: 4,980 files of each kind are written, and every saved system reloads identically from both formats.
- `docs/particles/captures` has a capture script for every pane (tree operations, timeline, inspector, texture picker, advanced fold, viewport, import browser, fork and reload, end cap and cost, export, templates and checks, save and reload, control points set by pre-emission on a tracer and a muzzle flash, model particles, dockable panes, the velocity, bounds, age and id overlays, and the README clip). The timeline lanes graph each system's particle count over time, and the Overlay chip in the viewport cycles through velocity arrows, system bounds, age color and particle ids. Selecting a module briefly rings the particles of its system. Up and Down step the number field under the pointer, R restarts the preview and Ctrl+F jumps to the module library search.
- Panes dock like the main window's: the Particle Editor's effect tree, inspector, timeline and game particle browser, and the VPK Browser's preview, can each be dragged by their header to the left, right, top or bottom edge, or onto another pane to stack with it, with a preview of where it will land. Splitters resize every pane and the line between stacked panes. When the window shrinks, panes give up space in proportion and never squeeze the view below its minimum. Layouts are remembered per plugin in the settings folder (not during headless runs), and `editpane`, `editpanesize` and `editpanereset` drive them from capture scripts. Run them with `--capture <prefix> --script-file <script> --particle-archive <pak01_dir.vpk>`.
- The editor's self-tests (37) cover editing, undo exactness, the schema, curves, gradients and expressions, simulation modules and end caps, templates making particles, A/B compare, deflate, and the video writer. Together with the KV3 text and binary round trip of all local systems, they run in `--self-test`.
- The preview orbits with the mouse and has play, pause, restart, speed and frame-to-fit. Shift-drag pans, the wheel zooms, and W, A, S, D, Q and E fly the camera while the pointer is over the preview.
- Opening a system places its control points where its own preview configuration (`m_controlPointConfigurations`) puts them, as Valve's editor does. Tracers, for example, get their end point 1024 units away.
- On Linux both plugins are built into the binary, and `--self-test` and `--particle-edit` run there too. Under WSL, `docs/particles/edit-full.txt` passes all 12 checks and saves into the same folder layout as on Windows.
- Control points are simulated: particles spawn at control point 0, and sphere, box and ring initializers spawn at the control point they name. Every control point a system uses is drawn as a small axis gizmo with a label and can be dragged in the view. The picked control point can stand still, orbit, sway or move in a line. The motion is part of the simulation, so scrubbing replays it exactly. When the selected module has an offset or position vector, a square handle is drawn at that point relative to the module's control point; dragging it edits the vector as one undo step. Vector fields in the inspector have a link button that scales all parts together.
- The simulation also covers parent inheritance (Inherit From Parent Particles, V1 and V2, Init From Parent Killed), scalar expressions, Lerp To Other Attribute, the float collections, distance to control point (initializer and operator), position warps, normal offset, creation noise, Noise and Vector Noise, plane and distance culls, Dampen To CP, Radius Decay, sequential paths, moving between points, grids, particle count and speed remaps, scalar-to-vector remaps, Cull, rotation around an axis, Normalize Vector, placing on the ground, transform-to-vector remaps, velocity from normals, Calculate Vector Attribute, Orient To 2D Direction, standard lights, CP snapshots placed at their control point, gradient vector inputs, sequence lifetimes, CP-to-vector and CP-to-scalar remaps, dot products, distances between CPs, Set To CP, Decay Maintain Count, Remap Scalar, Restart After Duration, and projected decals drawn flat on the ground as a soft darkening. Sprite textures whose channel mode takes alpha from RGB (`SPRITECARD_TEXTURE_CHANNEL_MIX_RGB_A_RGBALPHA`, used by the CS2 fireball heat and flame sheets) are decoded with that alpha, so explosions show their real smoke. Pre-emission operators run before each system steps and write the preview's 64 control points: single and multiple CP positions, distances between CPs, CP-to-CP remaps, CP to player (the editor camera), CP to the particles' center, Stop After CP Duration and Choose Random Children In Group. Each system keeps its own control points, inherited from its parent every step, so Set Per Child Control Point, its From Attribute variant and Set Child Control Points can hand each child system its own CPs from the parent's particles. Lit per-particle colors use their color range, since the preview has no scene lighting. Control points carry an orientation as well as a position: Set Control Point Orientation and Set CP Orientation To Point At CP write it, and transform-orientation remaps, CP orientation to rotation and yaw, Normal Align To CP and initial direction remaps read it into particle pitch, yaw, roll and normals, which model particles use to turn. Vector expressions and Velocity From CP take literal, control point, particle attribute, CP delta and velocity inputs, and cables draw as ropes. Lifespan From Velocity and Create From Plane Cache trace the world, which the preview does not have, so they leave particles as they are. Particles that live shorter than a step still show in the frame they are born, so 15 ms muzzle flashes appear. RtEnvCull has no world to trace against in the preview and leaves particles alone. Radial random velocity, Orient 2D Rel To CP (initializer and operator), Movement Place On Ground, vector collections and Set Control Points To Model Particles are simulated. Operators that read data the game fills at runtime (Set From CP Snapshot, skinned positions from snapshots, Lock To Bone, Snapshot Skin To Bones, Render Sound and Set CP To HMD) leave particles as they are, because the preview has no snapshots, bones, sound or headset. Controlpoint Light only lights particles, and the preview draws particles unlit. Initial Repulsion Velocity and Set CP To Impact Point trace the world, and Lightning Snapshot Generator only writes snapshot data, so they leave the preview unchanged too. Set Attribute To Scalar Expression also runs as an initializer, and Point Vector At Next Particle turns a vector attribute toward the next particle. Remap Velocity To Vector, Remap Direction To CP To Vector, Distance Between Vecs, Set Float Attribute To Vector Expression (dot product, distance and length), Create Spiral Sphere and Create From CPs are simulated too, and Enable Children From Parent Particle Count and Selectively Enable Children start only the children of their group that they name. Set Control Point To Vector Expression and Set Gravity To CP write control points before emission. Maintain Sequential Path spreads particles evenly between two control points, Velocity Matching Force steers particles toward the average direction and speed, and Decay Offscreen leaves particles alone because the preview keeps the whole effect in view. Color Interpolate Random, the cross product remap, Create In Epitrochoid, Movement Loop Inside Sphere and Difference Previous Particle are simulated as well. Each system tracks how fast its control points move between steps, which Remap Speed To CP and Remap CP Velocity To Vector read. Set CP To Vector copies a control point into a particle vector, and Remap Transform Visibility To Scalar treats every control point as fully visible. All 35,652 module uses in all 2,490 systems, across 179 classes, are simulated. The few that need a model, the screen or a GPU surface use a stand-in: the control point radius as the object's size, the viewer's position for screen-space points, sequence 0 for the model's animation, and soft sprites for implicit surfaces. 2,139 systems make particles when run alone; most of the rest have no emitter and are fed by a parent, or read control points the game sets. Float inputs can read a control point component, falling back to their literal value when that control point was never placed (`--particle-survey <pak01_dir.vpk> --particle-out <report>` lists them, plus every system that produces no particles when run alone).
- The stop button on the timeline stops the effect at the playhead: emitters end, end-cap children start, and End Cap Decay and End Cap Timed Decay run. Deferred lights draw as additive glows, and model particles draw their real meshes: each particle gets a copy of the model, scaled by its radius, turned by its roll and textured with the model's color map, with the mesh group chosen from the renderer's submodel field (the HE grenade's flecks pick one of 64 shapes this way). Only models that cannot be read fall back to wire boxes. The inspector shows each initializer's and operator's cost per step, and the stats line names the heaviest module.
- The selected module's emission shape (sphere radii, box, ring) is drawn in the view, along with a ground grid showing the X and Y axes.
- Clicking a particle shows its system, id, age, lifetime, radius and alpha, and selects its system. A stats line shows live particles, drawn quads, running systems, and the simulation cost per step.

![Particle Editor with the Counter-Strike 2 HE grenade explosion and its ten child systems](docs/media/particle-editor.png)

![Particle Editor with the module library open and a module's unset fields listed](docs/media/particle-library.png)

![Particle Editor save pane with the grenade explosion and a new child system](docs/media/particle-save.png)

![Particle Editor timeline with a loop range and onion skin on the grenade explosion](docs/media/particle-timeline.png)

![Particle Editor inspector with the curve editor and gradient stops of a CS2 blood spray renderer](docs/media/particle-inspector.png)

![Particle Editor viewport with the ground grid, control point 0 and the stats line on the grenade explosion](docs/media/particle-viewport.png)

![Particle Editor showing the CS2 assault rifle muzzle flash, whose 15 ms particles show in the frame they are born](docs/media/particle-flash.png)

![Particle Editor drawing the HE grenade debris as real model particles, each fleck a different mesh group](docs/media/particle-models.png)

![Particle Editor game particle browser with animated thumbnails of CS2 explosion systems](docs/media/particle-import.png)

![Particle Editor start page with live template thumbnails](docs/media/particle-start.png)

## Model Editor

A plugin (Ctrl+Alt+M) that opens any Counter-Strike 2 model from the VPK Browser's edit button. An outliner lists meshes, materials, body groups, LODs, the bone tree, attachments, hitbox sets, physics parts and animations. The viewport draws the model with its bones, the picked attachment and the hitboxes of the picked set as boxes and capsules on their bones (buttons in its corner turn bones and hitboxes off and physics shapes on: convex hulls from their half-edge data, spheres and capsules; a hitbox's fit button sizes it to the vertices weighted to its bone), and the inspector shows the picked item's fields; click a value to change it. Every edit is one undoable step, and the model saves as `.vmdl_c` at its game path under a chosen folder and is read back to confirm it is identical.

- `--model-roundtrip <pak01_dir.vpk> --model-out <report>` loads, saves and reloads every model: all 14,001 come back with identical blocks and the same meshes.
- `--model-edit-all <pak01_dir.vpk> --model-out <report> --model-work <folder>` edits a surface property, a physics shape and a bone sphere in every model, saves it to disk and reloads it: 14,001 of 14,001 pass.
- Vertices can be box-selected in the viewport (Ctrl-drag), grown along triangles, and moved or scaled as one undo step. Faces whose corners are all selected can be deleted, and the index buffer is written again.
- Picking a bone shows the vertices it moves, weighted. Selected vertices can be bound fully to a bone, which rewrites their blend data and extends the mesh's bone remapping table when needed. `--model-skin-all` binds vertices in all 377 skinned models and checks every vertex after reload: 377 of 377 pass.
- Physics parts can be moved and scaled. Convex hulls keep their planes consistent, and spheres and capsules follow. `--model-physics-all` checks all 1,371 models whose first part has such shapes: every hull stays inside its planes, every point is exact, and the edit reloads and undoes exactly.
- Game clips can be edited (rotate a bone across every frame) and saved as `.vnmclip_c` with Plumb's own encoder. Saved clips reload frame for frame. Re-encoding all 2,841 CS2 clips reproduces every pose within one quantization step.
- CS2 animation graphs (`.vnmgraph_c`) open in a graph pane with their control parameters and the active node chain. Changing a parameter re-evaluates the state machines and selectors and plays the clip they reach on the model. `--graph-all` checks all 232 graphs: every one reaches a clip, and driving their ID parameters reaches 832 distinct clips.
- Two-bone IK and look-at pose the skeleton on the skinned mesh: a chicken's foot can be lifted toward a point, or its head turned to look at one.
- Game clips can be keyframed. Rotation and translation keys on any bone are interpolated between frames and encoded into the clip, and a dope sheet above the timeline shows them. Bones that do not move in a clip are made animated by laying out the clip's compressed stream again. `--anim-keys-all` keys all 2,759 multi-frame clips and checks all 17.8 million baked rotations and 53.4 million translation values against the clip plus the keys.
- New clips can be started from scratch in the reference pose and keyed.
- The outliner, inspector, history and graph are dockable panes that can be moved to any edge and resized; the layout is saved per user.
- A model browser lists every model in the archive with search and rendered thumbnails, and models can be forked to new game paths.
- Models write out as `.vmdl` source in ModelDoc's node layout, with the mesh and animations in a `.glb` beside it. `--model-vmdl-all` writes all 14,001 and parses them back with every attachment, hitbox, body group and animation.
- A diff lists every field and buffer changed since the model was opened.
- Checks list missing bones, uneven weights, empty hitboxes, missing materials and broken joints. `--model-checks-all` checks all 14,001 models and catches a planted missing bone in all 768 skinned ones.
- Topology edits extrude, inset, bevel, split, weld, mirror, bridge and flip selected faces. Vertex and index buffers grow and draw calls are updated in place. `--model-geometry-all` runs them all on 13,977 models, checks the counts after a reload, and undoes each one to the original bytes.
- Normals and tangents are decoded and written in both of CS2's compressed formats and recomputed after topology edits and decimation. All 24.9 million compressed normals in the game encode back to the same direction.
- New meshes import from `.glb`, `.obj`, `.smd` and `.dmx` (keyvalues2 and binary DMX, read by Plumb's own reader) into any draw call, with UVs, normals, skin weights and missing bones added.
- Physics triangle meshes draw in the viewport, move and scale with their part, and get bounding-volume trees from Plumb's own builder. All 4,918 trees in the game check under Plumb's reading of the format.
- Viewmodel previews open the first-person arms with a weapon on the `wpn` bone and a glove on the hands, then play fire, reload, draw and inspect clips with the muzzle flash on the weapon's attachment. All 11 gloves and 81 weapons pair with the arms.
- Presets carry hitboxes, attachments and ragdoll joint limits from one model to another.
- The open model autosaves a minute after the last edit, and an A/B button swaps between it and a marked state, each with its own undo history.
- Models export to `.obj` and Valve `.smd` (skeleton and weights) with Plumb's own writers and import edited positions back. `--model-interchange-all` round-trips all 13,992 models with meshes both ways.
- New models start from templates (prop, character, weapon, knife, chicken, hostage), and hitboxes save and apply as presets by bone (`--model-presets-all`: 339 of 339).
- Edited models show in the Particle Editor as model particles and stand-ins.
- LODs decimate with Plumb's own quadric edge collapse, with seams and open edges locked and the real error reported. `--model-decimate-all` halves 10,138 models with no holes opened.
- Edited models and clips pack into VPKs at their game paths. `--model-vpk-all` packs 1,401 game models and reads every one back identically.
- Turntables export as PNG frames or H.264 MP4.
- Models render offline with Plumb's own path tracer in a studio, with soft area lights, a seamless floor, denoising and filmic tone mapping, as stills, turntables or animated clips.
- New skinned bodies build from smooth shapes placed on the skeleton, meshed with surface nets and weighted to their bones. Textures paint in 3D on the model with shapes, projected decals, patterns, grime and ray-traced occlusion.
- A viewmodel camera shows weapons from the first-person eye point, with CS2's 68-degree viewmodel field of view.
- Clips can be retargeted onto another skeleton by bone name and baked as new `.vnmclip_c` files, with translations scaled to the target's bone lengths. `--anim-retarget-all` retargets all 2,841 clips onto their own skeletons through another clip and gets every frame back.
- Edited models export as glTF binaries, with skin and animations, and an export reshaped in Blender imports back as a vertex edit. `--model-gltf-all` exports all 13,992 models with meshes and reads them back with identical positions, UVs, triangles, bone names and skin weights. It also imports moved positions back into each one, and every one reloads exactly.
- Physics joints can be listed, given new limits, added and removed. Any jointed model, such as an agent, can be previewed as a ragdoll that falls onto the ground and poses its skinned mesh. `--model-joints-all` edits and simulates all 83 jointed models; for 1,124 of their 1,134 joints, both frames agree on the anchor.
- Convex physics hulls can be rebuilt with Plumb's own quickhull, or made from selected mesh vertices, and written back in CS2's half-edge layout. `--model-hull-all` rebuilds all 7,470 non-empty hulls in the game: every one builds and keeps its vertices, the bounds, centroid and radius match, and 7,342 match Valve's stored volume exactly. The other 128 are stored polytopes that are not the convex hull of their own points.
- Skin weights of selected vertices can be added to, subtracted from, set, smoothed, normalized, mirrored left to right, auto-weighted from bone distance, and transferred from another mesh. Weights always keep four bones summing to exactly one. `--model-weights-all` runs all eight edits on every one of the 759 skinned models, reloading after each and checking every vertex: 759 pass.
- Bones can be renamed (in every block that names them, with physics name hashes recomputed), added, reparented with their world pose kept, and removed when nothing is skinned, attached or hit-tested to them. A bone's bind pose can be set; the inverse bind matrices below it follow so the mesh stays at rest. Attachments can be added and moved. `--model-skeleton-all` does all of this to every one of the 768 models with a skeleton (11,302 bones): 768 pass, reload identically and undo exactly.
- Meshes can be moved and scaled. The vertex buffers are decoded from both CS2 layouts (per-buffer `MVTX` blocks and packed `MBUF`/VBIB blocks, meshopt- or zstd-compressed) and written back as one undo step. Buffers that were meshopt-compressed are compressed again with Plumb's own meshopt vertex and index encoders. `--model-meshopt-all` re-encodes all 30,588 compressed buffers in the game and decodes them back exactly, at 411.75 MB against the original 411.58 MB. `--model-mesh-all <pak01_dir.vpk> --model-out <report> --model-work <folder>` moves the first mesh of every model, saves to disk, reloads, checks that exactly that mesh's vertices moved by the requested amount, then undoes. 13,992 of 13,992 models with a mesh pass (22.4 million vertices); the other 9 have no mesh.

Picking an animation in the outline plays it on the model with a timeline under the viewport: play, pause, stop back to the bind pose, scrub to any frame, and speed from 0.05x to 4x. Bones, hitboxes, attachments and attached effects follow the animated skeleton, so a muzzle effect rides along with the shoot clip. Frames are sampled by number, so the same frame always gives the same pose. Counter-Strike 2's standalone clips (`.vnmclip`, the animation-graph format) play too: their tracks are mapped onto the model's bones by name, so the AK-47 world model can play its viewmodel draw, reload and inspect clips through the weapon skeleton they carry.

- `--anim-roundtrip <pak01_dir.vpk> --model-out <report>` decodes every one of the 2,841 `.vnmclip_c` files and samples all 391,198 frames. All 10.4 million compressed rotations decode as valid quaternions, no read leaves its clip's data, and every clip's track count matches its skeleton. All `.vnmclip_c`, `.vnmskel_c` and `.vnmgraph_c` files also save and reload identically.

Picking an attachment shows a field for a particle system. Any CS2 effect (or a `.vpcf_c` saved by the Particle Editor) then plays in the viewport with control point 0 held on that attachment, so a muzzle flash sits on `muzzle_flash` and follows the model. The effect loader is shared with the VPK Browser.

![Model Editor with the AK-47 hitbox fitted to its bone's vertices](docs/media/model-hitboxes.png)

![Model Editor drawing the AK-47's convex physics hull](docs/media/model-physics.png)

![Model Editor with the chicken's head and tail vertices selected and lifted](docs/media/model-vertices.png)

![Model Editor showing the chicken's head_ENV skin weights](docs/media/model-weights.png)

![Model Editor posing the chicken with two-bone IK on a leg and look-at on the head](docs/media/model-ik.png)

![Model Editor browser with thumbnails of the Dust props](docs/media/model-browser.png)

![Model Editor showing the AK-47 drawing in the viewmodel camera](docs/media/model-viewmodel.png)

![Model Editor with neck and head keys on the chicken's idle clip in the dope sheet](docs/media/model-keys.png)

![Model Editor showing the FBI agent as a ragdoll after 1.5 seconds](docs/media/model-ragdoll.png)

![Model Editor replacing the AK-47's physics hull with the convex hull of its mesh](docs/media/model-hull.png)

![Model Editor painting weights onto the chicken's neck and smoothing them](docs/media/model-weightpaint.png)

![Model Editor bone panel after renaming the chicken's head, adding a comb bone and attachment, and moving the bind pose](docs/media/model-skeleton.png)

![Model Editor driving the chicken's animation graph into its Squat state](docs/media/model-graph.png)

![Model Editor with the chicken's idle clip edited to bend the neck, saved and reloaded](docs/media/model-clip-edit.png)

![Model Editor playing CS2 sparks on the AK-47's muzzle_flash attachment](docs/media/model-effects.png)

![Model Editor paused on frame 30 of the AK-47 reload, with the magazine pulled out](docs/media/model-animation.png)

### Showcase: Vex and the Redline karambit

Vex is an original masked mercenary in red and black, and Redline is an original skin for the CS2 karambit. Both are built only through the Model Editor's MCP tools, from the call lists in [docs/models/showcase](docs/models/showcase), and every picture and video below except the two Blender reference stills was rendered by Plumb's own path tracer and written by its own H.264 encoder.

1. `model_fork` copies a CS2 agent to `agents/models/vex/vex.vmdl`.
2. `model_body` builds the body and gear from `vex_body.txt`: 440 shapes on the agent's skeleton, with framed ellipsoids for layered deltoids, biceps, triceps and forearm heads, pecs, abs, obliques, lats, traps, quads, hamstrings and calves, grooves cut along the sternum and abs, and the gear in the same field: a belt with a steel and enamel buckle and pouches, an X harness with a chest ring, thigh holsters with grips and straps, two swords crossed on the back, gloves and boots. It meshes 213,434 vertices on a 27-million-cell grid and weights each to the bones of its nearest shapes.
3. `model_paint` paints the suit from `vex_paint.txt` on a 4096 canvas: crimson fabric with black flanks, shoulder caps and outer stripes, leather gloves and boots, every piece of gear in its own colour, almond lenses in black eye patches, a hex relief and noise for the fabric's normal map, grime and ray-traced occlusion. `material_texture` writes it as a BC7 `.vtex_c`.
4. The walk cycle is a new 32-frame clip keyed bone by bone with `model_key`, with keys solved from the bones' world axes so the feet stay planted.
5. The regular CS2 knife rides on the right hand through `model_companion`; `vex_karambit.json` renders the same walk with the Redline karambit.

The two description files are generated by [vex_build.py](docs/models/showcase/blender/vex_build.py), which lays the shapes out from the skeleton's joint positions. It also builds the same design in Blender as a reference; those two Cycles stills are the first pictures.

![Reference: the same design built and rendered in Blender Cycles](docs/media/showcase/vex-blender-dark.png)

![Reference in the light studio, Blender Cycles](docs/media/showcase/vex-blender-light.png)

![Vex mid-stride with the regular knife, built with model_body and model_paint and path-traced by Plumb](docs/media/showcase/vex-walk-dark.png)

![Vex in Plumb's light studio](docs/media/showcase/vex-walk-light.png)

![Vex from behind, with the crossed swords and harness](docs/media/showcase/vex-back.png)

![Vex with the Redline karambit, from vex_karambit.json](docs/media/showcase/vex-karambit-dark.png)

![The karambit in the light studio](docs/media/showcase/vex-karambit-light.png)

![The Redline karambit: an etched crimson hex scale on a black blade, a polished edge, V marks and a red-striped grip](docs/media/showcase/redline-dark.png)

![Redline in the light studio](docs/media/showcase/redline-light.png)

Videos: [the walk cycle](docs/media/showcase/vex-walk.mp4), [a walking turntable](docs/media/showcase/vex-turntable.mp4) and [the Redline turntable](docs/media/showcase/redline-turntable.mp4).

The recipes also write the game files to `build/showcase`: `vex.vmdl_c`, the walk clip as `.vnmclip_c`, the forked karambit model, and both textures as BC7 `.vtex_c` with mips.

## Material Editor

A plugin (Ctrl+Alt+L) for chams, weapon finishes and map materials. It opens any `.vmat_c` from the VPK Browser's edit button or starts from a template that forks a game material: chams through walls, chams visible only, glowing chams, lit chams, a map surface or a weapon finish. A sphere previews the edited material with its colour tint, and the parameter list edits the shader, textures, vectors, floats and integers, or adds flags such as `F_DISABLE_Z_BUFFERING`. Edits undo step by step, and the material saves as `.vmat_c` and is read back to confirm it is identical. The 14 `material_` MCP tools do the same from an assistant. [docs/materials](docs/materials/README.md) covers setup, templates, script commands and limits.

- `--material-roundtrip <pak01_dir.vpk> --material-out <report>` loads, saves and reloads every material: all 23,404 come back with identical blocks, shaders and parameters.
- `--material-edit-all <pak01_dir.vpk> --material-out <report> --material-work <folder>` sets or adds a colour tint and a depth flag in every material, saves it to disk and reloads it: 23,404 of 23,404 pass, and the material reader finds both edits.

![Material Editor with through-walls chams forked from the game's glow material](docs/media/material-chams.png)

![Material Editor with a Counter-Strike 2 weapon finish's parameters](docs/media/material-editor.png)

## Binary info

Headers for PE, ELF and Mach-O, sections, imports, exports, relocations, TLS, resources with icons, version info and manifests, certificates, the Rich header, debug directories, an entropy graph, packer and compiler detection, and a rule matcher in the style of YARA.

![Binary info with the DOS and Rich headers](docs/media/binary_info.png)

## Diff

Tools > Compare with file analyzes a second build and pairs its functions with the open file's. The Diff view shows a changed function's two versions side by side, aligned line by line.

![Diff view of a changed function](docs/media/diff.png)

## Patching

- Assemble over an instruction (Ctrl+Alt+A) in 64-, 32- or 16-bit x86 code and on every table-driven processor, write bytes (Ctrl+Alt+B), revert (Ctrl+Alt+R).
- Patched bytes are highlighted and the image is re-analyzed. Patch > Write patched copy writes a new file; the original is not modified.

## IDA and Ghidra

- Opens IDA databases directly.
- Runs IDC scripts with IDA 7 and 8 built-ins.
- Imports names, comments and prototypes from IDC dumps, Ghidra XML, `.map` files and `nm` output, with rebasing.
- Exports names, comments and prototypes as IDC or Ghidra Python, and structures as a C header.

## Workspace

- Up to 16 tabs in two split panes: listing, graph, C, hex, binary info, call graph, Fitting, Gauge, Process, Debugger and Diff.
- Dockable browser: functions, imports, exports, strings, sections, classes, structures, references, search, notes, comparison and inspector.
- Projects (`.plumb`) store names, comments, bookmarks, number formats, variables, types, prototypes, structures, breakpoints, patches, Fitting classes and the Gauge address list.
- Undo and redo with a named history (Ctrl+H), command palette (Ctrl+Shift+P), command line.
- Dark and light themes with configurable fonts and colors.

| | |
| --- | --- |
| ![C view](docs/media/pseudocode.png) | ![Graph view](docs/media/graph.png) |
| ![Recovered classes](docs/media/classes.png) | ![Debugger paused at a breakpoint](docs/media/debugger.png) |
| ![Classes recovered from Itanium type info](docs/media/classes_itanium.png) | ![Hex view](docs/media/hex_light.png) |
| ![Call graph](docs/media/calls.png) | ![Patched instruction](docs/media/patch.png) |

## Scripting

All three languages have access to functions, names, comments, prototypes, instructions, cross-references, strings, sections, imports, bytes, patches, structures and decompiled output.

- **Plumb Script** (`.psc`): C-like language.
- **Python** (`.py`): Plumb's own implementation with `import plumb`.
- **IDC** (`.idc`): IDA scripts run unmodified.

Each language compiles to x86-64 machine code and falls back to its interpreter for anything the JIT does not cover: a single statement such as a Plumb Script `switch` or an IDC `try`, a whole function such as a Python generator, or the whole script when it cannot be compiled at all (ARM64 builds). Output is identical either way; the self-test runs every script case in both modes and checks that the fallback cases still compile the code around them. Settings > Scripts turns the JIT off, `--no-jit` does the same on the command line for the window, the MCP server and headless `--psc` runs, and File > Run script file without the JIT (Alt+Shift+F7) runs one script interpreted. Best of five runs, Debug build:

| Script | JIT | Interpreted |
| --- | --- | --- |
| Plumb Script, 5M-step integer loop | 16 ms | 288 ms |
| Plumb Script, `fib(25)` | 6 ms | 20 ms |
| Plumb Script, `switch` in a 1M-step loop | 77 ms | 134 ms |
| IDC, 5M-step integer loop | 10 ms | 588 ms |
| IDC, `fib(25)` | 30 ms | 36 ms |
| Python, 5M-step integer loop | 42 ms | 182 ms |
| Python, `fib(25)` | 26 ms | 41 ms |

![The same script in each language, run with the JIT and interpreted](docs/media/scripting_modes.png)

```c
var users = callers(locate("VirtualAlloc"));

for (var i = 0; i < len(users); i++)
    set_name(users[i], format("allocates_%d", i));
```

Scripts run with Alt+F7, rerun with Ctrl+F7, or by dropping the file on the window. See [docs/scripting](docs/scripting/README.md) for the three languages and the API.

## MCP server

`Plumb.exe --mcp [file]` runs headless as an MCP server over standard input and output. [docs/mcp](docs/mcp/README.md) covers setup for Claude Code, Claude Desktop, VS Code and Cursor, with every tool's arguments.

```
{ "command": "C:\\tools\\Plumb.exe", "args": [ "--mcp" ] }
```

Tools: `open_binary`, `binary_info`, `list_functions`, `disassemble`, `decompile`, `xrefs_to`, `calls_from`, `list_strings`, `list_imports`, `list_exports`, `search_code`, `query_functions`, `read_bytes`, `emulate`, `compare_with`, `rename`, `set_comment`, `set_note`, `set_prototype`, `run_script`, `save_project`.

Plugins can add their own tools through the plugin API (`mcp_tool_count`, `mcp_tool`, `mcp_call`). The server loads every plugin for the session without changing which plugins the app has enabled. The Particle Editor adds 24 `particle_` tools that need no binary open:

- `particle_archive`, `particle_list_systems`: open a Source 2 archive and list its systems.
- `particle_new` (sprite, smoke, sparks, tracer, trail, rope or explosion, with a name), `particle_open` (a game path, or a `.vpcf` or `.vpcf_c` on disk).
- `particle_effect` (systems and numbered modules), `particle_module`, `particle_text`, `particle_classes`, `particle_class`. [docs/particles/classes.md](docs/particles/classes.md) is generated from these two and lists every module class with its category, preview support and parameters.
- `particle_set` (dotted field paths, vectors as space-separated numbers), `particle_add_module`, `particle_remove_module`, `particle_move_module`, `particle_preset`.
- `particle_add_child` (new, link or fork), `particle_fork` (make a linked game system editable).
- `particle_control_point`, `particle_simulate` (live particles per system, bounds and module cost, with an optional stop time for end caps), `particle_checks`.
- `particle_undo`, `particle_redo`, `particle_history`.
- `particle_save` writes `.vpcf` and `.vpcf_c` files into any folder, or one `.vpk`. `particle_verify` reopens both formats and compares them with the edited effect.

A test session over stdio opens the CS2 grenade explosion and edits two fields. It forks a game system in as a child, forks a linked child, and adds a module and a preset. It then moves control point 0, simulates, saves, and verifies that 3 of 3 saved systems reload identically from `.vpcf` and from `.vpcf_c`.

The Model Editor adds 19 `model_` tools: `model_archive`, `model_list`, `model_open`, `model_outline`, `model_fields`, `model_set`, `model_fit_hitbox`, `model_animations`, `model_pose`, `model_game_clips`, `model_game_clip`, `model_effect`, `model_stats`, `model_bones`, `model_undo`, `model_redo`, `model_history`, `model_save` and `model_verify`. The Material Editor adds 14 `material_` tools: `material_archive`, `material_list`, `material_open`, `material_new` (chams and map templates), `material_show`, `material_set`, `material_add`, `material_shader`, `material_rename`, `material_undo`, `material_redo`, `material_history`, `material_save` and `material_verify`. [docs/mcp](docs/mcp/README.md#material-tools) lists their arguments.

## Keys

| Key | Action | Key | Action |
| --- | --- | --- | --- |
| G | Go to address or name | F5 | Decompile |
| Space | Graph or text | Tab | Switch between C and disassembly |
| X | References | N | Rename |
| Y | Set type or prototype | ; or / | Comment |
| H R B F | Number format | Ctrl+D | Bookmark |
| \\ | Hide casts | Ctrl+Num âˆ’ / + | Collapse or expand locals |
| Ctrl+, | Settings | Ctrl+Shift+, | Colors |
| Alt+F7 | Run script | Ctrl+F7 | Rerun script |
| Alt+Shift+F7 | Run script without the JIT | | |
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
| Ctrl+7 | Process | Ctrl+8 | Debugger |
| Ctrl+9 | Diff | Ctrl+0 | Wire |
| Ctrl+Alt+T | Tap | W | What writes this (Gauge, Fitting) |

## Building

Requirements: Visual Studio 2022 or the Build Tools with the C++ desktop workload and the Clang tools for Windows, and a Windows 10/11 SDK.

Windows:

```
msbuild plumb.sln -p:Configuration=Release -p:Platform=x64
```

Output: `build\release\windows\Plumb.exe`, with the plugins in `build\release\windows\plugins\` (`vpk.dll`, `particles.dll`). `--software` selects the CPU renderer.

Linux (static executable with its own X11 client, renderer and font engine, cross-built from Windows):

```
msbuild props\unix.proj
```

Output: `build\release\linux\plumb`. The Linux build is one static executable, so the VPK Browser, Particle Editor, Model Editor and Material Editor are compiled in and listed as built-in plugins.