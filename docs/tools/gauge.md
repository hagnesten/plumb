# Gauge

Gauge (Ctrl+6) scans a process's memory for values and keeps the addresses worth watching. It reads the process being debugged, or any running process picked with the Process button at the top of the view.

## Scanning

1. Pick the value type: Byte, 2 bytes, 4 bytes, 8 bytes, Float, Double, Text, UTF-16 or Bytes.
2. Pick the comparison and type the value. First scan searches all readable memory.
3. Change the value in the target, pick a comparison for the next scan, and scan again. Each next scan only checks the previous results.

| First scan | Next scan |
| --- | --- |
| Exact value, bigger than, smaller than, between two values, unknown initial value | Exact value, bigger, smaller, between, changed, unchanged, increased, decreased, increased by, decreased by |

Options:

- **Hex** reads the typed value as hexadecimal.
- **Aligned** checks only addresses aligned to the value's size. Turn it off to find packed or unaligned values.
- **Writable only** skips read-only memory such as code and constants.
- **Ignore case** applies to text scans.
- Float and double comparisons allow a small tolerance, so a value shown with fewer digits still matches.
- A Bytes pattern such as `48 8B ?? 05` matches any byte at `??`.

Scans run on all cores and keep snapshots of memory between scans rather than the whole result list, so multi-gigabyte processes scan in well under a second on a modern machine.

## The address list

Double-click a result to add it to the address list on the right. Each entry has a description, a type and a live value, and is saved with the project.

- **Freeze** writes the value back many times a second, so the target cannot change it.
- **Edit** a value by double-clicking it.
- **Remove** deletes the selected entries.

## Pointer scans

A heap address changes every time the target starts. A pointer scan finds paths from static addresses, such as `game.exe+1AAC0`, through pointers to the value:

1. Select an entry and click Pointer scan. Results appear under Pointer paths, shortest first.
2. Restart the target, find the value again, and click Rescan to keep only the paths that still lead to it.

Pointer paths can be added to the address list like any other result. Their addresses are recomputed every time they are read.
