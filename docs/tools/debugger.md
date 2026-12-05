# Debugger

Debug > Start (F9) runs the open executable under the debugger; Debug > Attach (Ctrl+Alt+P) connects to a running process, or to a GDB server when given `host:port`. The Debugger view (Ctrl+8) holds the controls that do not fit in the listing.

## Keys

| Key | Action |
| --- | --- |
| F9 | Start or continue |
| Shift+F9 | Run and record coverage |
| F7, F8, Shift+F8 | Step into, step over, step out |
| F4 | Run to the cursor |
| F12 | Pause |
| Ctrl+F2 | Stop debugging |
| F2, Shift+F2 | Toggle a breakpoint, set its condition |

The listing and the C view follow the instruction pointer.

## Registers

The Registers tab lists the general registers, the flags as individual toggles, and the SSE and AVX registers as XMM and YMM lanes. Values are edited by clicking them while the process is paused; the change is written to the thread immediately.

## Call stack

The Call stack tab unwinds the paused thread using the unwind tables in each module (`.pdata` on x64), falling back to frame pointers for 32-bit code. Each frame shows its address, function name and module. Double-click a frame to show it in the listing.

## Breakpoints

The Breakpoints tab adds and edits breakpoints:

- **Location**: an address, a name, or `module+offset`, which stays valid when the module loads at a different address.
- **Kind**: software, or hardware on execute, write or read/write, with a size.
- **Condition**: an expression such as `rax == 0` or `[rsp+8] > 0x10`. The breakpoint stops only when it is true.
- **Log**: a message printed when the breakpoint is hit, with `{expression}` placeholders such as `rcx={rcx}`. A log-only breakpoint prints and continues without stopping.

## Exceptions

The Exceptions tab sets what happens for each exception code: stop at the first chance, stop only when unhandled, or pass it to the program. Codes not in the list use the default.

## Run trace

Run trace single-steps the thread for a chosen number of instructions and writes each address, instruction and the registers it changed to a text file. The trace stops early at a breakpoint or exception.

## Platforms

All of the above works on Windows. The Linux ptrace debugger and the GDB remote client support breakpoints, conditions, hardware watchpoints, stepping, threads and memory, but not yet register editing, unwound call stacks, exception rules or run traces.
