# Type libraries

The decompiler takes API prototypes and structure layouts from prebuilt type libraries in `assets/typelibs`. They are produced by Plumb's own C preprocessor and parser from the real headers, so the library is the source of truth instead of hand-written tables.

| Library | Built from | Functions | Structs | Unions | Typedefs | Size |
|---|---|---|---|---|---|---|
| `windows-x64.ptl` | Windows SDK 10.0.26100 + MSVC CRT | 16,083 | 4,493 | 336 | 10,358 | 2.6 MB |
| `windows-x86.ptl` | same headers, 32-bit layout | 15,863 | 4,492 | 332 | 10,364 | 2.6 MB |
| `linux-x64.ptl` | glibc + kernel uAPI headers | 2,849 | 198 | 47 | 367 | 174 KB |
| `linux-arm64.ptl` | glibc 2.44 + kernel 7.3 uAPI, aarch64 | 2,999 | 204 | 46 | 390 | 180 KB |
| `linux-armhf.ptl` | glibc 2.44 + kernel 7.3 uAPI, ARM EABI hard-float | 2,411 | 190 | 46 | 364 | 157 KB |
| `linux-riscv64.ptl` | glibc 2.44 + kernel 7.3 uAPI, RV64 | 2,839 | 192 | 46 | 367 | 172 KB |
| `android-arm64.ptl` | bionic + Android kernel uAPI, API level 35 | 1,106 | 204 | 20 | 286 | 84 KB |

Plumb picks the library from the opened binary: PE files use the Windows library for their architecture. ELF files use the library for their processor: ARM64, ARM, RISC-V 64 and x86-64 Linux, and Android for ARM64 binaries that carry `.note.android.ident` or link bionic's `libc.so`. Mach-O files use the ARM64 or x86-64 Linux library. When a library is missing, the next closest one is used. The library is looked up next to the executable in `typelibs/`, then in the repository's `assets/typelibs/` during development.

The ARM, RISC-V and Android libraries are built from the Ubuntu cross packages (`libc6-dev-*-cross`, `linux-libc-dev-*-cross`) and bionic's public headers. Plumb supplies its own compiler headers (`stddef.h`, `stdarg.h`, `limits.h` and the like) from `assets/typelibs/compiler`, so no GCC or Clang installation is needed.

Rebuild the libraries with a Debug build:

```
Plumb.exe --build-typelibs <repo>\assets\typelibs --linux-root <sysroot> --cross-root <cross sysroot> --android-root <android sysroot>
```

`--only <name>` rebuilds one library, for example `--only linux-armhf`.

## Before and after on ARM64 Linux

`struct stat` puts `st_mode` at offset 16 on ARM64, where x86-64 has `st_nlink`. With only the x86-64 library the field was misnamed and cast; with `linux-arm64.ptl` it reads as written:

```c
// linux-x64 library
if ( (*(_DWORD *)(&__buf.st_nlink) & 0xF000) == 0x4000 )

// linux-arm64 library
if ( (__buf.st_mode & 0xF000) == 0x4000 )
```

## Before and after on Android

bionic's `pthread_attr_t` is 56 bytes, glibc's is 64, and `__system_property_get` exists only in bionic:

```c
// linux-arm64 library
if ( (int)__system_property_get("ro.build.version.sdk", a1) < 1 )
pthread_attr_t __attr; // [xsp+0h] [xbp-40h] BYREF
v4 = pthread_create(&__attr.__size[56], &__attr, a1, a2);

// android-arm64 library
if ( __system_property_get("ro.build.version.sdk", a1) < 1 )
pthread_attr_t __attr; // [xsp+0h] [xbp-40h] BYREF
__int64 v6; // [xsp+38h] [xbp-8h] BYREF
v4 = pthread_create(&v6, &__attr, a1, a2);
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
