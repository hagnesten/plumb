# Plumb documentation

## Using Plumb

- [Binary info](tools/binary-info.md): headers, sections, imports, resources, certificates, entropy, detection and rules.
- [Gauge](tools/gauge.md): scanning a process's memory for values and pointer paths.
- [Fitting](tools/fitting.md): building and editing structures over live memory.
- [Process](tools/process.md): processes, threads, modules, memory, handles, heaps and environment.
- [Debugger](tools/debugger.md): breakpoints, stepping, registers, call stacks, exceptions and tracing.
- [Compare and Diff](tools/diff.md): pairing functions across two builds and reading changes side by side.
- [Type libraries](decompiler/type-libraries.md): where the decompiler's API prototypes and structures come from.
- [Particle Editor](particles/README.md): setting up the game files, opening, editing, previewing and saving Source 2 particle effects. [Module classes](particles/classes.md) lists every class and its parameters.

## AI assistants

- [MCP server](mcp/README.md): connecting Claude Code, Claude Desktop, VS Code, Cursor or any MCP client, and every binary and particle tool with its arguments.

## Scripting

- [Overview](scripting/README.md): choosing a language and running scripts.
- [Plumb Script](scripting/plumb-script.md), [Python](scripting/python.md), [IDC](scripting/idc.md).
- [API reference](scripting/api.md) and [examples](scripting/examples.md).

## Development

- [Building](development/building.md): Windows, Linux and the type libraries.
- [Testing](development/testing.md): self-tests, headless captures and script checks.
- [Code style](development/code-style.md): file layout, formatting and naming rules.
- [Source layout](development/layout.md): what each source folder contains.