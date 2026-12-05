# Scripting

Plumb runs scripts in three languages. All three reach the same API, so anything one language can do, the others can too. Pick the one that matches the code you already have.

| | Plumb Script | Python | IDC |
| --- | --- | --- | --- |
| Extension | `.psc` | `.py` | `.idc` |
| Syntax | C | Python 3 | IDA's IDC |
| Values | 64-bit integers, text, lists | Python objects, big integers | longs, floats, strings, objects |
| Execution | JIT to x86-64, interpreter fallback | JIT to x86-64, interpreter fallback | JIT to x86-64, interpreter fallback |
| API access | direct, by name | `import plumb` | IDA names, with Plumb's API for the rest |
| Best for | quick one-off edits, ported C, speed | larger tools, data processing | scripts written for IDA |

The pages:

- [Plumb Script](plumb-script.md): the language, its C compatibility and its built-in functions.
- [Python](python.md): Plumb's own Python 3 implementation and the `plumb` module.
- [IDC](idc.md): running IDA scripts, what is supported and where Plumb differs.
- [API reference](api.md): every function scripts can call, grouped by area.
- [Examples](examples.md): the same tasks written in all three languages.

## Running a script

| Action | How |
| --- | --- |
| Run a file | File > Run script file (Alt+F7), or drop the file on the window |
| Run the last file again | Ctrl+F7 |
| Run from the command line in the output pane | `run C:\scripts\tag.psc`, or `psc <statement>` for one line of Plumb Script |
| Run headless | `Plumb.exe --psc script.psc --open file.exe --out output.txt` (Debug builds) |
| Run from an AI assistant | `Plumb.exe --mcp` exposes `run_script`, with `language` set to `psc`, `python` or `idc` |

The language is chosen by the file extension. Output goes to the output pane, or to the `--out` file when run headless.

## Behaviour common to all languages

- **Undo.** Everything a script changes is one undo step, so Ctrl+Z after a script reverts all of it.
- **Analysis.** Functions that read the analysis fail until it has finished. A script that opens a file calls `wait()` before using it.
- **Errors.** A parse error stops the script before anything runs. A runtime error stops it at that point and reports the file, line and column. Changes made before the error stay, and are still one undo step.
- **No prompts.** Scripts cannot stop to ask a question. Put the values a script needs at its top.
- **Limits.** Plumb Script stops after 200 million steps, so a runaway loop cannot hang the application.
