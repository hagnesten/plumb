# Compare and Diff

**Tools > Compare with file** loads a second build of the open binary, analyzes it, and pairs its functions with the open file's. The Compare panel lists every function as same, changed, only here or only there. Changed pairs come first, sorted by similarity, lowest first.

Functions are paired in this order. A function paired by an earlier step is not considered again by a later one.

| Step | Pairs two functions when |
| --- | --- |
| Identical bytes | Their position-independent byte hash is unique in both files and equal. |
| Same name | Both have the same meaningful name from symbols, exports or signatures. |
| Same structure | Their block, instruction, call and mnemonic counts are unique in both files and equal. |
| Call graph | They are called by, or call, an already paired function, and are each other's best match at 75% or more. |
| Address order | They sit alone in the same gap between two paired functions. |
| Similar shape | They score 85% or more and differ in size by under a quarter. |

Similarity weights the mnemonic mix most, then instruction, block, call and return counts.

Picking a paired function opens the **Diff** view: both versions' C side by side, aligned line by line. Changed lines are tinted amber, lines only in this file red, and lines only in the other file green. Addresses are ignored when lines are compared, so code that only moved does not show as changed. Double-click a line to jump to it in this file.

From a script, `compare(path)` returns the four counts and `close_compare()` drops the second file.
