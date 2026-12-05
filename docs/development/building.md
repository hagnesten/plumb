# Building

Plumb builds with Visual Studio 2022 and its bundled Clang (`ClangCL` toolset). There are no other dependencies.

## Windows

| Configuration | Command | Output |
| --- | --- | --- |
| Debug | `msbuild plumb.vcxproj /p:Configuration=Debug /p:Platform=x64 /m` | `build\debug\windows\Plumb.exe` |
| Release | `msbuild plumb.vcxproj /p:Configuration=Release /p:Platform=x64 /m` | `build\release\windows\Plumb.exe` |

Win32 and ARM64 platforms build to `build\<config>\windows-x86` and `build\<config>\windows-arm64`.

- **Debug** compiles every file separately, with optimizations on and `PLUMB_DEBUG` and `PLUMB_HARNESS` defined. It contains the self-tests and the headless modes (`--self-test`, `--capture`, `--psc`, `--decompile`, `--build-typelibs`).
- **Release** is a unity build (MSBuild groups source files into larger translation units), optimized for size, without the test harness. A clean rebuild takes about 10 seconds and the executable is about 5 MB.
- ThinLTO is off by default because it made the executable larger at this optimization level. Pass `/p:plumb_lto=true` to turn it on.

## Linux

```
msbuild props\unix.proj /m
```

This cross-compiles a static, libc-free x86-64 ELF to `build\release\linux\plumb` with the LLVM tools that ship with Visual Studio. Sources are read from the `Makefile`. Always pass `/m`; without it the build runs on a single node.

- Files are compiled in unity groups, one group per parent folder and optimization level. Hot code (decoders, analysis, the decompiler lifter, the debugger, the renderer) is built with `-O2` one file at a time; the rest with `-Os`.
- A clean build takes about 8 seconds, and a build with nothing changed about 2 seconds.
- `props\unix.proj` also builds Linux ARM64 and a debug flavor through its properties.

## Type libraries

The decompiler reads API prototypes and structure layouts from `assets/typelibs/*.ptl`. Plumb looks for them in a `typelibs` folder beside the executable, then in the repository's `assets/typelibs`. To rebuild them from the installed Windows SDK and a Linux sysroot:

```
build\debug\windows\Plumb.exe --build-typelibs <repo>\assets\typelibs --linux-root <sysroot>\
```

See [type libraries](../decompiler/type-libraries.md).

## Size and time budget

Measure the Release executable, the Linux binary and a clean rebuild before and after each feature. A change should not grow any of them by more than 10% without a reason that is worth it.
