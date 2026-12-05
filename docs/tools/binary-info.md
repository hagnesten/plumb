# Binary info

View > Binary info (the Headers tab) describes the open file's structure. It works on PE, ELF and Mach-O files, including universal Mach-O binaries. DOS, NE and crash-dump files keep their own header pages.

The tabs depend on the format:

| Tab | PE | ELF | Mach-O | Shows |
| --- | --- | --- | --- | --- |
| Headers | yes | yes | yes | Every header field with its file offset, raw value and meaning. PE adds the Rich header with decoded tool versions and a checksum check, the TLS directory with its callbacks, and the load configuration. ELF adds the dynamic section. Mach-O lists every load command. |
| Sections | yes | yes | yes | Sections with addresses, file ranges, flags and entropy. PE shows the overlay after the last section; ELF shows program headers too. |
| Imports | yes | yes | yes | PE imports by module, including delay-loaded and bound ones. ELF needed libraries and undefined dynamic symbols. Mach-O linked libraries with versions. |
| Exports | yes | yes | | PE exports with ordinals and forwarders. ELF defined dynamic or static symbols. |
| Relocations | yes | yes | | PE base relocation blocks with counts per type. ELF relocation sections. |
| Resources | yes | | | The resource tree, with the icon, version information and manifest previewed above it. |
| Certificates | yes | | | Authenticode entries: digest algorithm, and subject, issuer, serial and validity for each certificate. |
| Debug | yes | | | Debug directory entries: CodeView PDB path, GUID and age, POGO sections, reproducible-build hash, extended characteristics. |
| Notes | | yes | | Build ID, ABI tag, GNU properties, `.gnu_debuglink`, compiler comments and DWARF presence. |
| Signature | | | yes | The code signature: identifier, hash type, flags, team, and the signing certificates. |
| Entropy | yes | yes | yes | A graph of entropy across the file with section bands and a packing threshold, and the section table. Hover reads the value at a point; clicking opens the bytes in the Hex view. |
| Detection | yes | yes | yes | The file format, compiler and linker, language, packer, protector and installer, and heuristics such as writable entry sections or a tiny import table, each with the evidence that matched. |
| Rules | yes | yes | yes | Runs YARA-style rules against the file. |

## Using the tables

- The filter box narrows a table to rows whose name, value or meaning contains the text. Headings stay with their matching rows.
- Double-clicking a row with an offset opens that position in the Hex view.

## Rules

The Rules tab runs a built-in rule set, or a rules file whose path is typed into the field, when Run is clicked. The language is a subset of YARA:

```
rule anti_debug : behavior
{
    meta:
        description = "Debugger checks through well known APIs"
    strings:
        $a = "IsDebuggerPresent"
        $b = "CheckRemoteDebuggerPresent" wide ascii
        $c = { 4D 5A ?? ?? [2-4] 9? }
    condition:
        uint16(0) == 0x5A4D and 2 of them
}
```

- Strings: text with `nocase`, `wide` and `ascii`; hex strings with `??` and nibble wildcards and `[n-m]` jumps.
- Conditions: `and`, `or`, `not`, comparisons, `+`/`-`, `$a`, `#a` (count), `@a` (first offset), `$a at n`, `$a in (a..b)`, `n of (...)`, `any of them`, `all of them`, `filesize`, `entrypoint`, and `uint8`/`uint16`/`uint32`/`int8`/`int16`/`int32` reads with `be` variants.
- Results list every rule, matched rules first, with each string's hit count and first offsets.

## Detection signatures

Detection uses section names, header fields, the Rich header, certificate data and byte patterns. Byte patterns that would only appear in a packer's loader stub are searched in the place they occur, such as the first 4 KB for UPX or the end of the file for PyInstaller, which keeps tools that merely mention these names from being misidentified.
