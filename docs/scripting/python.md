# Python

Plumb runs Python 3 scripts (`.py`) with its own Python implementation. No CPython installation is needed, and none is used.

```python
import plumb

for f in plumb.functions():
    if len(plumb.refs_to(f)) > 20:
        print(hex(f), plumb.name(f))
```

## The `plumb` module

Every function in the [API reference](api.md) is available under the same name, such as `plumb.decompile(f)`, `plumb.locate("main")` or `plumb.debug_start()`. Numbers, text and lists convert both ways, `None` stands for a missing result, and `bytes` objects become lists of numbers.

## Execution modes

| Mode | Behaviour |
| --- | --- |
| Interpret | Everything runs in the tree-walking interpreter. This is the reference behaviour. |
| JIT | The default. A function is compiled to x86-64 after its second call, or on its first call when it contains a loop. Integer arithmetic, comparisons, locals and `for ... in range` loops run as native code, about three times faster in loops. |
| AOT | Every function is compiled before the script starts. |

Choose a mode with `# plumb: interpret`, `# plumb: jit` or `# plumb: aot` in the first three lines of a script, or set the default with `setting("python_jit", 0)` and `setting("python_aot", 1)`. Results are the same in every mode; the self-tests run all 117 Python cases in each one.

## Language support

Supported: classes with single inheritance, generators (`yield`, `yield from`, `send`), exceptions with CPython's messages, arbitrary-precision integers, f-strings, comprehensions, `with`, decorators, and the common built-ins. The `math` module is available.

Not supported: `match`, `async`, `:=`, `eval`/`exec`, multiple inheritance, and modules other than `plumb` and `math`.
