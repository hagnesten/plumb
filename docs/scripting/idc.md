# IDC

Plumb runs IDA's IDC scripts (`.idc`) with its own IDC engine, which compiles to x86-64 and falls back to an interpreter, so scripts written for IDA 7 and 8 work without changes. They run like any other script, and their edits are one undo step.

```c
#include <idc.idc>

static main() {
    auto ea;
    for (ea = get_next_func(0); ea != BADADDR; ea = get_next_func(ea))
        msg("%a %s %d\n", ea, get_func_name(ea), get_func_attr(ea, FUNCATTR_END) - ea);
}
```

## Language

IDC as IDA defines it:

- `static` functions, with `main()` run after loading.
- `auto` and `extern` variables holding longs, floats, strings and objects.
- C operators, and string slices such as `s[1:3]`, which can also be assigned.
- `try`/`catch`/`throw` with IDA's exception objects (`description`, `file`, `line`).
- Classes with constructors, single inheritance, `Base::method(this, ...)`, `__getattr__`/`__setattr__`, `&` references and function values.
- `#include`, `#define` with parameters, `#ifdef` and `#if`.

Conversions follow IDA: `"a" + 65` is `"aA"`, `"10" * 2` is `20`, and floats print the IDA way, such as `1.0e-1`.

Plumb adds `+=` and the other compound assignments, `typeof(x)`, `chr(n)`, `new Class(...)`, default parameter values, and object literals `{ name: 1 }` and `[1, 2, 3]`.

## `<idc.idc>`

The header is built in. Its constants (`BADADDR`, `FUNCATTR_*`, `SEARCH_*`, `o_*`, `fl_*`, `dr_*`, `SN_*`, `FF_*`, `INF_*`, `SEGATTR_*`) are always defined, and the include line is skipped.

## Functions

Both the current names and the older aliases work.

| Area | Functions |
| --- | --- |
| Output and text | `msg`, `print`, `warning`, `error`, `sprintf`/`form` (with `%a`), `strlen`, `substr`, `strstr`, `toupper`, `tolower`, `atol`, `xtol`, `atoa`, `ltoa`, `ord`, `trim`, `strfill`, `rotate_left`, `value_is_*`, `long`/`float`/`char`, `object`, `hasattr`/`getattr`/`setattr`/`delattr`, `firstattr`/`nextattr`/`lastattr`/`prevattr`, `qexit` |
| Bytes | `get_wide_byte`/`Byte`, `get_wide_word`/`Word`, `get_wide_dword`/`Dword`, `get_qword`/`Qword`, `get_bytes`, `get_original_byte`, `patch_byte`/`PatchByte` and the word, dword and qword forms, `is_loaded`, `get_strlit_contents`, `get_flags`/`get_full_flags`/`GetFlags` with `is_code`, `is_tail`, `is_head`, `has_value` and the other flag tests |
| Names and comments | `get_name`/`Name`, `set_name`/`MakeName`/`MakeNameEx`, `get_name_ea_simple`/`LocByName`, `get_cmt`/`GetCommentEx`, `set_cmt`/`MakeComm`/`MakeRptCmt`, `get_func_cmt`, `set_func_cmt` |
| Data items | `create_byte`/`MakeByte`, `create_word`, `create_dword`, `create_qword`, `create_float`, `create_double`, `create_strlit`/`MakeStr`, `make_array`/`MakeArray`, `del_items`/`MakeUnkn`, `is_byte`, `is_word`, `is_dword`, `is_qword`, `is_float`, `is_double`, `is_strlit`, `get_item_size`, `get_item_head`, `get_item_end`. Items show in the listing as `db`/`dw`/`dd`/`dq`/`du` rows and are saved with the project. |
| Functions and segments | `add_func`/`MakeFunction`, `get_func_attr`, `get_func_flags`, `get_next_func`/`NextFunction`, `get_prev_func`, `get_func_name`/`GetFunctionName`, `get_func_off_str`, `find_func_end`, `decompile`, `get_first_seg`/`FirstSeg`, `get_next_seg`/`NextSeg`, `get_segm_start`, `get_segm_end`, `get_segm_name`/`SegName`, `get_segm_attr`, `get_inf_attr`, `get_imagebase` |
| Code and cross-references | `here`/`ScreenEA`, `jumpto`/`Jump`, `next_head`/`NextHead`, `prev_head`/`PrevHead`, `get_item_size`, `get_item_head`, `get_item_end`, `print_insn_mnem`/`GetMnem`, `print_operand`/`GetOpnd`, `get_operand_value`, `get_operand_type`, `generate_disasm_line`/`GetDisasm`, the code and data reference walkers (`get_first_cref_to`/`RfirstB`, `Rfirst`, `Rnext`, `DfirstB`, ...), `get_xref_type`, `find_binary`/`FindBinary`, `find_text`, `find_code`, `SetType`/`apply_type` and `get_type`/`GetType` on prototypes, `auto_wait` |

Any [API](api.md) function that IDA does not define can be called from IDC under its Plumb name.

## Differences from IDA

- A function Plumb does not provide stops the script with an error naming it, such as `The IDC function 'create_struct' is not supported in Plumb.`
- `add_func` adds a function at a start Plumb's analysis missed and analyzes again; the end argument is ignored, because Plumb finds the end itself.
- `exec_idc`, `eval`, `call_system` and the other ways of running outside code are refused.
- Names and listing text are Plumb's (`fn_140001000`, `0x28`).
- Only data a script or the user defined is a data item. `next_head` steps over other data, and bytes between functions that nobody typed are not heads.
- The header is not a segment. `.rsrc` and `.reloc` are.
- Floats are doubles, where IDA keeps 25 digits.
- Object destructors are not called.

## Porting from IDA

Most scripts run as they are. Scripts that create data items, define functions or call outside programs need those parts removed. Scripts that depend on IDA's exact listing text, for example parsing `GetDisasm` output, may need their patterns adjusted to Plumb's spelling.
