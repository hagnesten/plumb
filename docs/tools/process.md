# Process

The Process view (Ctrl+7) shows what is running and the state of one process. Double-click a process in the Processes tab to inspect it; the other tabs then describe that process.

| Tab | Columns |
| --- | --- |
| Processes | Icon, name, ID, parent, architecture, thread count, memory, path. |
| Threads | ID, state and wait reason, priority, start address with its module, TEB address, stack range, context switches. |
| Modules | Name, base, size, file version, company, path. |
| Memory | Base, size, allocation base, state, type, protection, and the module or mapped file that owns the region. |
| Handles | Value, object type, granted access, and the object's name where it has one. |
| Heaps | Base, size, region count and kind. |
| Environment | The command line, image path, current directory and every environment variable. |

- The filter box narrows the current tab.
- The Processes and Threads tabs refresh every two seconds while the view is shown. The other tabs read once when they are opened; Refresh reads them again.
- **Open in Gauge** makes Gauge and Fitting read the inspected process.
- Double-clicking a module or memory region opens its address in Fitting.

On Linux the same information comes from `/proc`.
