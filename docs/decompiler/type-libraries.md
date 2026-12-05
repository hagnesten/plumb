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
| `windows-ddk-x64.ptl` | WDK 10.0.28000 `ntifs.h`, `ntstrsafe.h`, `fltKernel.h`, `wdmsec.h`, `aux_klib.h`, `wsk.h`, `ntimage.h` | 3,473 | 2,374 | 492 | 6,528 | 1.0 MB |
| `macos-x64.ptl` | Apple open-source libSystem headers, x86-64 | 1,660 | 423 | 24 | 873 | 179 KB |
| `macos-arm64.ptl` | same headers, ARM64 | 1,649 | 409 | 19 | 881 | 173 KB |

Plumb picks the library from the opened binary: PE files use the Windows library for their architecture, and x64 kernel drivers use the driver library. A PE file counts as a driver when its subsystem is native or it imports from `ntoskrnl.exe`, `hal.dll` or `FLTMGR.SYS`. ELF files use the library for their processor: ARM64, ARM, RISC-V 64 and x86-64 Linux, and Android for ARM64 binaries that carry `.note.android.ident` or link bionic's `libc.so`. Mach-O files use the macOS library for x86-64 or ARM64. When a library is missing, the next closest one is used. All libraries are linked into the executable (Windows resources, and `.incbin` data in the Linux build), so a copied `Plumb.exe` or `plumb` needs no other files. A `typelibs/` folder next to the executable, or the repository's `assets/typelibs/` during development, overrides the built-in copy.

The ARM, RISC-V and Android libraries are built from the Ubuntu cross packages (`libc6-dev-*-cross`, `linux-libc-dev-*-cross`) and bionic's public headers. Plumb supplies its own compiler headers (`stddef.h`, `stdarg.h`, `limits.h` and the like) from `assets/typelibs/compiler`, so no GCC or Clang installation is needed.

The driver library is built from the `km` and `shared` include folders of the `Microsoft.Windows.WDK.x64` and `Microsoft.Windows.SDK.CPP` NuGet packages, version 10.0.28000.3231, with `_KERNEL_MODE`, `_AMD64_` and `NTDDI_VERSION` set for Windows 10 and later.

The macOS libraries are built from Apple's open-source releases on github.com/apple-oss-distributions: Libc-1752.120.2, xnu-12377.121.6, libpthread-539.100.4, Libm-2026, Libinfo-600, libmalloc-812.100.31, dyld-1378, libplatform-375.120.2 and libdispatch-1542.100.32. The headers are laid out as an SDK's `usr/include` the way the projects install them: Libc's `Begin-Libc` blocks are removed, xnu's `sys/_symbol_aliasing.h` and `sys/_posix_availability.h` are generated as xnu's scripts do for a macOS 14 minimum, and `TargetConditionals.h` and `os/availability.h`, which are not published, are replaced by short versions that only set the target and drop availability attributes.

Rebuild the libraries with a Debug build:

```
Plumb.exe --build-typelibs <repo>\assets\typelibs --linux-root <sysroot> --cross-root <cross sysroot> --android-root <android sysroot> --ddk-root <wdk include root> --macos-root <macos sysroot>
```

`--only <name>` rebuilds one library, for example `--only linux-armhf` or `--only windows-ddk-x64`.

## Pointer typedefs and nested members

A parameter typed with a pointer typedef such as `PIRP` or `PDEVICE_OBJECT` is treated as a pointer to its structure, and member lookups descend into nested structures and unions until a member of the accessed size is found. The first union alternative is used unless another one matches the access size.

## Before and after on beep.sys

`beep.sys` from Windows 11, decompiled with the user-mode `windows-x64` library and with `windows-ddk-x64`. The prototypes of `IofCompleteRequest`, `IoStartPacket` and the dispatch routines type the IRP, and the IRP fields read by name:

```c
// windows-x64 library
__int64 __fastcall DispatchDeviceControl(__int64 a1, __int64 a2)
  v3 = *(_DWORD *)(*(_QWORD *)(a2 + 184) + 24i64) - 0x10000;
  *(_DWORD *)(a2 + 48) = v5;
  *(_QWORD *)(a2 + 56) = 0i64;
  IofCompleteRequest(a2, 0);

// windows-ddk-x64 library
__int64 __fastcall DispatchDeviceControl(PDEVICE_OBJECT a1, PIRP a2)
  CurrentStackLocation = a2->Tail.Overlay.CurrentStackLocation;
  a2->IoStatus.Status = v5;
  a2->IoStatus.Information = 0i64;
  IofCompleteRequest(a2, 0i64);
```

The driver's initialization gets `IoCreateDevice` with a `UNICODE_STRING` local and the dispatch table filled by name:

```c
struct _UNICODE_STRING DestinationString; // [rsp+40h] [rbp-18h] BYREF
PDEVICE_OBJECT DeviceObject; // [rsp+70h] [rbp+18h] BYREF
RtlInitUnicodeString(&DestinationString, L"\\Device\\Beep");
result = IoCreateDevice(a1, 0xA0u, &DestinationString, 1u, 0x100u, 0, &DeviceObject);
DeviceObject->Flags |= 4;
v3 = DeviceObject->DeviceExtension;
a1->DriverStartIo = DriverStartIo;
a1->MajorFunction[14] = DispatchDeviceControl;
```

![beep.sys driver initialization typed with the WDK library](../media/driver_types.png)

## Before and after on macOS

A small x86-64 Mach-O executable linked against `libSystem.B.dylib`, decompiled with the Linux fallback and with `macos-x64`. `struct stat` puts `st_size` at offset 96 on macOS, where glibc has `st_mtim.tv_nsec`; `sysctlbyname` exists only in libSystem; `suseconds_t` is 32 bits on Darwin. Darwin symbol variants such as `stat$INODE64` use the prototype of the plain name.

```c
// linux-x64 library
__int64 v2; // [rsp+60h] [rbp-F0h] BYREF
printf("size %lld\n", v5.st_mtim.tv_nsec);
sysctlbyname("hw.ncpu", &v1, &v2, 0, 0);
printf("time %ld.%06d\n", v0.tv_sec, *((_DWORD *)&v0 + 2));

// macos-x64 library
size_t oldlenp; // [rsp+60h] [rbp-F0h] BYREF
printf("size %lld\n", v5.st_size);
sysctlbyname("hw.ncpu", &v1, &oldlenp, 0i64, 0i64);
printf("time %ld.%06d\n", v0.tv_sec, v0.tv_usec);
```

![Mach-O main typed with the macOS library](../media/macos_types.png)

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