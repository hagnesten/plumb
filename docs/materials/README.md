# Material Editor

The Material Editor is a plugin for editing Source 2 materials (`.vmat_c`): chams, weapon finishes and map surfaces. It edits the compiled material directly. Every block is kept, and a saved file reloads with the same blocks.

## Setup

1. Load the VPK Browser and the Material Editor from the Plugins tab.
2. Open `game\csgo\pak01_dir.vpk` in the VPK Browser.
3. Pick any `.vmat_c` and press the pencil button in the material view, or open the Material Editor tab (Ctrl+Alt+L) and start from a template.

## Window

- **Preview.** The left pane shows the material on a sphere. Drag to orbit and scroll to zoom. The preview reads the edited material, not the file in the archive, so changes show at once. `g_vColorTint` tints the colour texture; a material without one shows its tint as a flat colour.
- **Parameters.** The right pane lists the shader, then textures, vectors, floats, integers and attributes. Click a value to edit it. Floats and integers take a number or a sum such as `-90+10`. Vectors take up to four numbers separated by spaces. The filter box narrows the list by name.
- **History.** Below the parameters. Every edit is one step; click a step to go back to it. Ctrl+Z and Ctrl+Y undo and redo.
- **Save.** The header holds a folder field and a save button. The material is written as `.vmat_c` under that folder at its game path, then read back and compared block by block. The status line says whether it reloaded identically.

## Templates

Each template forks a material that ships with Counter-Strike 2 and saves under `materials/custom/`:

| Template | Base material | What it changes |
| --- | --- | --- |
| Chams through walls (`chams_xqz`) | `materials/dev/glowproperty.vmat`, `solidcolor.vfx` | Sets `g_vColorTint` and adds `F_DISABLE_Z_BUFFERING` = 1 |
| Chams visible only (`chams_flat`) | `materials/dev/glowproperty.vmat` | Sets `g_vColorTint` |
| Chams glowing (`chams_glow`) | `materials/effects/glows/solid_white_glow.vmat`, `csgo_complex.vfx` with self-illumination | Sets `g_vColorTint` and `g_vSelfIllumTint` |
| Chams lit (`chams_lit`) | `materials/effects/ui_white_model_translucent.vmat`, `csgo_simple.vfx` | Sets `g_vColorTint` |
| Map surface (`map_surface`) | `materials/ar_baggage/cart/airport_bag_cart_1.vmat`, `csgo_simple.vfx` | Nothing; edit its textures and values |
| Weapon finish (`weapon_finish`) | `materials/models/weapons/customization/paints/vmats/aa_fade.vmat`, `csgo_customweapon.vfx` | Nothing; edit its four colours, pattern and wear |

## Textures

`material_texture` (MCP) and `mattexture` (script) turn a PNG into a compiled texture (`.vtex_c`) at a game path such as `materials/vex/vex_suit_color.vtex`, written under a folder like a saved material. The writer is in `src/assets/vtex_write` and lays the file out the way Counter-Strike 2's own textures are:

- A `RED2` block with the source file as input dependency and the texture compiler as special dependency, then the `DATA` block: the 40-byte texture header (version 1, reflectivity, width, height, depth 1, format, mip count), a 32x32 DXT5 fallback image (extra data 1) and the per-mip size table (extra data 4, marked uncompressed).
- Pixel data follows the resource, smallest mip first. Block formats stop the chain when the shorter side reaches 4 pixels (a 1024x512 BC7 texture has 8 mips); uncompressed formats go down to 1x1.
- Mips are box-filtered from the full image, with area weights for odd sizes. Colour textures are filtered in linear light; with `data` (normal, mask and other data maps) the values are averaged as they are. Reflectivity is the average linear colour, or the plain average for data maps, with average alpha in the fourth value.

| Format | Name | Notes |
| --- | --- | --- |
| `bc7` | BC7 (20) | Default. Plumb's own encoder in `src/assets/bc7_encode`: modes 0 to 7, the best partitions by line-fit residual, rotations for modes 4 and 5, least-squares endpoint refinement, exact solid colours. Uses every core. |
| `rgba8888` | RGBA8888 (4) | Uncompressed, reads back bit-exact. |
| `bgra8888` | BGRA8888 (28) | Uncompressed, the layout most uncompressed game textures use. |
| `dxt1`, `dxt5` | DXT1 (1), DXT5 (2) | `src/assets/dxt_encode`; DXT1 ignores alpha. |

Setting a texture parameter points an existing parameter (such as `g_tColor`) at the new game path as one undo step. Texture parameters the material does not have cannot be added, because the material's external reference list would also have to change.

## Script commands

Capture scripts and the console accept:

| Command | What it does |
| --- | --- |
| `matopen <game path>` | Opens a material from the open archive. |
| `matnew <template> [name]` | Starts from a template. |
| `matset <name> <value>` | Sets a parameter. |
| `matadd <name> <value>` | Adds a parameter, or sets it if it exists. |
| `matshader <name>` | Changes the shader. |
| `matpick <name>` | Highlights a parameter. |
| `matundo`, `matredo` | Undo and redo. |
| `matsave <folder>` | Saves and compares. |
| `mattexture <format> <game path> <parameter or -> <png path>` | Writes the PNG as `.vtex_c` under the save folder and points the parameter at it. Add `-data` to the format (`bc7-data`) for normal and data maps. |

[captures/open.txt](captures/open.txt) is the script behind the screenshots.

## MCP

The 15 `material_` tools are listed in [docs/mcp](../mcp/README.md#material-tools).

## Gates

| Command | Result on Counter-Strike 2 |
| --- | --- |
| `--material-roundtrip <pak01_dir.vpk> --material-out <report.txt>` | Every one of the 23,404 materials is loaded, saved and reloaded with identical blocks, and its shader and parameters read back the same. |
| `--material-edit-all <pak01_dir.vpk> --material-out <report.txt> --material-work <folder>` | Every material gets `g_vColorTint` set or added and `F_DISABLE_Z_BUFFERING` set or added, is saved to disk, reloads with identical blocks, and the material reader finds both edits: 23,404 of 23,404. |
| `--texture-roundtrip <pak01_dir.vpk> --material-out <report.txt> --texture-every 20` | Every 20th of the 76,692 textures (3,835): 3,824 decode to 2D 8-bit RGBA (4 cube maps and 7 HDR textures skipped). All 3,824 are written as RGBA8888 and read back bit-exact, and all 34,233 smaller mips match Plumb's own box-filtered chain. Every 10th of those (375, 8 larger than 2048 skipped) is written as BC7: every mip reads back, mean PSNR 52.6 dB, aggregate 47.7 dB, lowest 31.5 dB, 10 below 38 dB (small icons with alpha and noisy normal maps). About 11 minutes on a Debug build. `--texture-limit`, `--texture-bc7-every`, `--texture-largest` (4096) and `--texture-bc7-largest` (2048) change the sample. |
| `--self-test <report.txt>` | Parameter listing, vector and sum input, refusal of bad input, adding parameters in sorted order, minus signs that type back unchanged, and undo back to the original bytes. For textures: every BC7 mode, partition, rotation and index selector packs a block the decoder reads back with the error the encoder measured; solid colours are exact; a two-colour split is exact; DXT5 and BC7 ramps stay above 32 and 45 dB; mips average in linear light for colour and in plain values for data; a 13x7 texture in all five formats reads back through the texture reader with every mip; and a 64x32 BC7 texture stops its mips at 4 pixels. |

## Limits

- The preview draws the colour texture with its tint and the normal, roughness and occlusion maps where the material has them. It does not run the game's shaders, so weapon finishes show their colour texture, not the composited paint.
- Textures are referenced by game path. PNG images can be written as new `.vtex_c` files; painting on textures is not done yet. The texture writer does not write cube maps, volume textures, arrays, sprite sheets, HDR formats or LZ4-packed mips.
- New parameters can be integers, floats and vectors. Adding a texture parameter is not supported yet, because the resource's external reference list would also have to change.