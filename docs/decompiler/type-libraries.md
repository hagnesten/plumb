# Type libraries

The decompiler takes API prototypes and structure layouts from prebuilt type libraries in `assets/typelibs`. They are produced by Plumb's own C preprocessor and parser from the real headers, so the library is the source of truth instead of hand-written tables.

| Library | Built from | Functions | Structs | Unions | Typedefs | Size |
|---|---|---|---|---|---|---|
| `windows-x64.ptl` | Windows SDK 10.0.26100 + MSVC CRT | 16,083 | 4,493 | 336 | 10,358 | 2.6 MB |
| `windows-x86.ptl` | same headers, 32-bit layout | 15,863 | 4,492 | 332 | 10,364 | 2.6 MB |
| `linux-x64.ptl` | glibc + kernel uAPI headers | 2,829 | 197 | 47 | 367 | 172 KB |

Plumb picks the library from the opened binary: PE files use the Windows library for their architecture, ELF and Mach-O files use the Linux one. The library is looked up next to the executable in `typelibs/`, then in the repository's `assets/typelibs/` during development.

Rebuild the libraries with a Debug build:

```
Plumb.exe --build-typelibs <repo>\assets\typelibs --linux-root <sysroot>\
```

## Before and after on devenv.exe

Same binary, same 1,951 functions, decompiled with the previous hand-written tables and with the `windows.h` library.

| | Tables | Library |
|---|---|---|
| Typed structure locals | 31 | 66 |
| Structure field accesses | 681 | 818 |
| Functions with fewer anonymous variables | | 149 |

`VirtualQuery` now types its buffer and names the field that is tested:

```c
// tables
__int64 Buffer; // [rsp+20h] [rbp-68h] BYREF
char v8; // [rsp+44h] [rbp-44h]
result = VirtualQuery(a1, &Buffer, 0x30ui64);
if ( (v8 & 0x44) != 0 )

// library
struct _MEMORY_BASIC_INFORMATION Buffer; // [rsp+20h] [rbp-68h] BYREF
result = VirtualQuery(a1, &Buffer, 0x30ui64);
if ( (*(_BYTE *)(&Buffer.Protect) & 0x44) != 0 )
```

`GlobalMemoryStatusEx` gets a `MEMORYSTATUSEX`, so the size field and the page file totals read as fields:

```c
// tables
memset(&Buffer, 0, 0x40ui64);
Buffer = 64;
v13 = v18 * v17;

// library
memset(&Dst, 0, sizeof(Dst));
Dst.dwLength = 64;
Dst.ullTotalPageFile = v16 * v15;
```
