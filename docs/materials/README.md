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

[captures/open.txt](captures/open.txt) is the script behind the screenshots.

## MCP

The 14 `material_` tools are listed in [docs/mcp](../mcp/README.md#material-tools).

## Gates

| Command | Result on Counter-Strike 2 |
| --- | --- |
| `--material-roundtrip <pak01_dir.vpk> --material-out <report.txt>` | Every one of the 23,404 materials is loaded, saved and reloaded with identical blocks, and its shader and parameters read back the same. |
| `--material-edit-all <pak01_dir.vpk> --material-out <report.txt> --material-work <folder>` | Every material gets `g_vColorTint` set or added and `F_DISABLE_Z_BUFFERING` set or added, is saved to disk, reloads with identical blocks, and the material reader finds both edits: 23,404 of 23,404. |
| `--self-test <report.txt>` | Parameter listing, vector and sum input, refusal of bad input, adding parameters in sorted order, minus signs that type back unchanged, and undo back to the original bytes. |

## Limits

- The preview draws the colour texture with its tint and the normal, roughness and occlusion maps where the material has them. It does not run the game's shaders, so weapon finishes show their colour texture, not the composited paint.
- Textures are referenced by game path. Painting on textures, importing images and writing new `.vtex_c` files are not done yet.
- New parameters can be integers, floats and vectors. Adding a texture parameter is not supported yet, because the resource's external reference list would also have to change.