# Examples

The same tasks in each language. Every script on this page was run against a 64-bit Windows executable and produced the output shown.

## The five largest functions

Plumb Script:

```c
int main(void) {
    var all = functions();
    var shown = [];

    for (int rank = 0; rank < 5; rank++) {
        uint64_t pick = 0;
        int pick_size = -1;

        for (int i = 0; i < len(all); i++) {
            int size = function_size(all[i]);

            if (size > pick_size && !contains(shown, all[i])) {
                pick = all[i];
                pick_size = size;
            }
        }

        append(shown, pick);
        printf("%6d  %s\n", pick_size, name(pick));
    }

    return 0;
}
```

Python:

```python
import plumb

sizes = sorted(((plumb.function_size(f), f) for f in plumb.functions()), reverse=True)

for size, f in sizes[:5]:
    print(f"{size:6d}  {plumb.name(f)}")
```

IDC:

```c
#include <idc.idc>

static main() {
    auto ea, best, best_size, rank, size;
    auto taken = object();

    for (rank = 0; rank < 5; rank++) {
        best = BADADDR;
        best_size = -1;
        for (ea = get_next_func(0); ea != BADADDR; ea = get_next_func(ea)) {
            size = get_func_attr(ea, FUNCATTR_END) - ea;
            if (size > best_size && !hasattr(taken, ltoa(ea, 16))) {
                best = ea;
                best_size = size;
            }
        }
        setattr(taken, ltoa(best, 16), 1);
        msg("%6d  %s\n", best_size, get_func_name(best));
    }
}
```

Output from all three:

```
  9154  fn_14000FEC8
  4586  fn_140053DB0
  4563  fn_140005A10
  2790  fn_140021BF0
  2702  fn_14001DBE8
```

## Name the callers of an import

Plumb Script, written the way JavaScript would write it:

```js
let target = locate("GetSystemTimeAsFileTime");
let users = callers(target);
let renamed = 0;

for (let i = 0; i < len(users); i++) {
    if (starts(name(users[i]), "fn_")) {
        set_name(users[i], format("uses_GetSystemTimeAsFileTime_%d", i));
        renamed++;
    }
}

console.log(len(users), "callers,", renamed, "renamed");
```

Python:

```python
import plumb

users = plumb.callers(plumb.locate("GetSystemTimeAsFileTime"))
renamed = 0

for i, f in enumerate(users):
    if plumb.name(f).startswith("fn_"):
        plumb.set_name(f, f"uses_GetSystemTimeAsFileTime_{i}")
        renamed += 1

print(len(users), "callers,", renamed, "renamed")
```

IDC:

```c
#include <idc.idc>

static main() {
    auto target = get_name_ea_simple("GetSystemTimeAsFileTime");
    auto ref, func, count = 0, renamed = 0;

    for (ref = get_first_cref_to(target); ref != BADADDR; ref = get_next_cref_to(target, ref)) {
        func = get_func_attr(ref, FUNCATTR_START);
        count++;
        if (substr(get_func_name(func), 0, 3) == "fn_") {
            set_name(func, sprintf("uses_GetSystemTimeAsFileTime_%d", count - 1), SN_NOWARN);
            renamed++;
        }
    }

    msg("%d callers, %d renamed\n", count, renamed);
}
```

Output from all three:

```
2 callers, 2 renamed
```

## Comment register-clearing instructions

```c
var all = functions();

for (var i = 0; i < len(all); i++) {
    for (var a = all[i]; a != none && a < function_end(all[i]); a = next(a)) {
        if (mnemonic(a) == "xor" && operand_register(a, 0) == operand_register(a, 1))
            set_comment(a, "zero");
    }
}
```

## Stop at the entry point under the debugger

```c
add_breakpoint(entry());
debug_start();

if (debug_wait(5000) == "paused")
    printf("stopped at %s, rsp = %x\n", hex(pc()), register("rsp"));

debug_continue();
debug_wait();
```
