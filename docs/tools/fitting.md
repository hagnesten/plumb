# Fitting

Fitting (Ctrl+5) lays structures over live memory. Each class is a list of typed fields at an address; values update while the process runs, and a field that changes is highlighted briefly.

## Classes and addresses

- The class list on the left holds every class in the project. Selecting one shows its fields at its address.
- A class's address can be a number or an expression: `game.exe+1A40`, or `[[game.exe+10]+18]+4`, where brackets read a pointer. Expressions are re-evaluated on every read, so a class follows an object even when it moves.
- Classes are saved with the project.

## Fields

Fields can be integers of every size, hex views, floats, doubles, booleans, pointers, ASCII and UTF-16 text, 2D, 3D and 4D vectors, 3x3 and 4x4 matrices, arrays, nested class instances and vtables. Retyping keeps the layout: a field that grows takes bytes from the padding after it, and one that shrinks leaves padding behind.

| Key | Action |
| --- | --- |
| Q | 8-byte hex |
| D | 32-bit integer |
| F | float |
| E | double |
| B | bool |
| P | pointer |
| T, U | ASCII text, UTF-16 text |
| V | 3D vector |
| M | 4x4 matrix |
| A | array |
| C | nested class instance |
| L | vtable |
| R | guess types for the selected bytes from their current values |
| N | rename the field |
| Insert | add 8 bytes (Shift+Insert adds 64) |
| Delete | remove the selected fields |
| Enter | follow a pointer into a new class |
| Backspace | go back |

Fields can be dragged to reorder them. Values are edited in place by double-clicking them.

## Guessing

Guessing reads the bytes and picks a type for each slot: pointers into modules or the heap, vtables (pointers to arrays of code pointers, labelled with function names), text, floats that look like real numbers, and small integers.

## Objects

Any pointer to a C++ object is named by its class. Plumb reads the object's vtable pointer in the live process and the type information next to the vtable: MSVC RTTI (the complete object locator, type descriptor and class hierarchy) or GCC and Clang type info. This works for objects from any module, including ones Plumb has not analyzed. A pointer field shows `zoo::Dog : zoo::Animal`, and the header shows the class of the object at the class's own address. For modules built without RTTI, the vtable is matched against the classes recovered from constructors in the open file, such as `class_140017348`. From a script, `object_type(address)` returns the same text.

## Export

- **Copy C header** and **Save C header** write the classes as C structs, in dependency order, with offset comments and a `static_assert` for each size.
- **To structs** adds the classes to the project's structures, so the decompiler can use them for variables and arguments.
