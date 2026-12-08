# MCP server

Plumb runs as a Model Context Protocol server over standard input and output. An AI assistant connected to it can analyze binaries and build and edit particle effects with the same code the app uses. Nothing is installed: the client starts `Plumb.exe --mcp` when it needs it and stops it when the session ends.

## What you need

- A built Plumb. A release build lands in `build\release\windows\` (see [Building](../development/building.md)). Keep the `plugins` folder next to `Plumb.exe`: the particle tools come from `plugins\particles.dll` and the archive reading from `plugins\vpk.dll`. On Linux the plugins are built into `build/release/linux/plumb`.
- For the particle tools, a Source 2 archive. For Counter-Strike 2 that is `pak01_dir.vpk` in the game's `game\csgo` folder, usually `C:\Program Files (x86)\Steam\steamapps\common\Counter-Strike Global Offensive\game\csgo\pak01_dir.vpk`. Plumb only reads it.

Use full paths everywhere. The server's working directory is whatever the client picks.

## Command line

```
Plumb.exe --mcp [file]
```

`file` is optional and opens a binary or `.plumb` project before the first request. The server prints only JSON-RPC on standard output. It loads every plugin for the session without changing which plugins the app has enabled, and it never writes the app's settings.

## Connecting a client

### Claude Code

```bash
claude mcp add plumb --scope user -- "C:\tools\plumb\Plumb.exe" --mcp
```

`--scope user` makes it available in every project; leave it out to add it to the current project only. `claude mcp list` shows whether it connected. To share it with a repository, put the same entry in `.mcp.json` at the repository root:

```json
{
  "mcpServers": {
    "plumb": { "command": "C:\\tools\\plumb\\Plumb.exe", "args": [ "--mcp" ] }
  }
}
```

### Claude Desktop

Settings > Developer > Edit Config opens `%APPDATA%\Claude\claude_desktop_config.json`. Add Plumb under `mcpServers` and restart the app:

```json
{
  "mcpServers": {
    "plumb": { "command": "C:\\tools\\plumb\\Plumb.exe", "args": [ "--mcp" ] }
  }
}
```

### VS Code

`.vscode/mcp.json` in the workspace, or MCP: Open User Configuration for every workspace:

```json
{
  "servers": {
    "plumb": { "type": "stdio", "command": "C:\\tools\\plumb\\Plumb.exe", "args": [ "--mcp" ] }
  }
}
```

### Cursor

`%USERPROFILE%\.cursor\mcp.json`, or `.cursor/mcp.json` in a project:

```json
{
  "mcpServers": {
    "plumb": { "command": "C:\\tools\\plumb\\Plumb.exe", "args": [ "--mcp" ] }
  }
}
```

### Linux

The same entries work with the Linux binary:

```json
{ "command": "/opt/plumb/plumb", "args": [ "--mcp" ] }
```

### Any other client

Start `Plumb.exe --mcp` as a stdio server. It speaks MCP over newline-delimited JSON-RPC 2.0 and answers `initialize`, `tools/list` and `tools/call`.

## Binary tools

Open a file first; every other tool works on the open file. Addresses are hex (`140001000`), names, or `+RVA`.

| Tool | Arguments | What it does |
| --- | --- | --- |
| `open_binary` | `path` | Opens a Windows executable, DLL or `.plumb` project and analyzes it. |
| `binary_info` | | Format, machine, image base, entry point, sections, symbol source and analysis counts. |
| `list_functions` | `filter`, `offset`, `limit` (200) | Functions with address, size, callers and name. |
| `disassemble` | `address`, `count` | A whole function, or `count` instructions from any address. |
| `decompile` | `function` | C for the function containing the address, with the names and types set so far. |
| `xrefs_to` | `address` | Every reference: function, offset and kind (call, jump, read, write, address). |
| `calls_from` | `function` | Functions and imports a function calls. |
| `list_strings` | `filter`, `offset`, `limit` (200) | Strings with their addresses. |
| `list_imports`, `list_exports` | `filter` | Imports by module with slot addresses; exports with addresses or forwarders. |
| `search_code` | `text` | Searches instruction text. `#0x40` finds immediates, `c:text` searches the decompiled C. |
| `query_functions` | `query` | Conditions joined with `and`: `calls X`, `calledby X`, `refs text`, `name X`, `size > N`, `callers > N`, `blocks > N`, `instructions > N`, `thunk`, `leaf`, `noreturn`, `exported`, `entry`, `named`, `noted`, `typed`; `not` negates. |
| `read_bytes` | `address`, `count` (64, at most 4096) | Hex and ASCII. |
| `emulate` | `function`, `registers` | Runs a function in the x86 emulator and reports the result, imports called and strings written. Decoded strings become comments. |
| `compare_with` | `path`, `show_same` | Pairs functions with another build and lists changed, added and removed ones. |
| `rename` | `address`, `name` | Renames a function, label or global. An empty name resets it. |
| `set_comment` | `address`, `text` | Comment on an address. Empty text removes it. |
| `set_note` | `function`, `text` | The note describing what a function does. |
| `set_prototype` | `function`, `prototype` | A C prototype such as `int __fastcall parse(char* text, int length)`. |
| `run_script` | `source`, `language`, or `path` | Runs `source` as Plumb Script (`psc`, the default), Python or IDC, or a `.psc` file by `path`, and returns what it printed. See [scripting](../scripting/README.md). |
| `save_project` | | Saves names, comments, notes, types and patches to the `.plumb` file beside the binary. |

## Particle tools

These need no binary. Start with `particle_archive`, then `particle_open` or `particle_new`. Module numbers come from `particle_effect`; system 0 is the root.

| Tool | Arguments | What it does |
| --- | --- | --- |
| `particle_archive` | `path` | Opens a Source 2 archive such as `pak01_dir.vpk`. |
| `particle_list_systems` | `filter`, `limit` (100) | Particle systems in the archive. |
| `particle_new` | `template`, `name` | A new effect from a template: sprite, smoke, sparks, tracer, trail, rope or explosion. |
| `particle_open` | `path` | A game path such as `particles/explosions_fx/explosion_hegrenade_brief.vpcf`, or a `.vpcf` or `.vpcf_c` file on disk. Children load as linked game systems. |
| `particle_effect` | | Every system with its index, path and linked state, every module numbered, and the children with their delays. |
| `particle_module` | `system`, `module` | One module as KV3 text. `module` -1 gives the system settings. |
| `particle_text` | `system` | A whole system as the `.vpcf` text that `particle_save` writes. |
| `particle_set` | `system`, `module`, `key`, `value` | Sets a field. Nested fields use dots (`m_InputValue.m_flLiteralValue`), array items use numbers (`m_Gravity.2`), vectors and colors take space-separated numbers. Missing fields are added. |
| `particle_add_module` | `system`, `class` | Adds a module by class, such as `C_OP_BasicMovement`. |
| `particle_remove_module` | `system`, `module` | Deletes a module or child entry. |
| `particle_move_module` | `system`, `module`, `direction` | -1 moves it up, 1 down, within its section. |
| `particle_preset` | `system`, `preset` | Adds gravity, drag, fade, grow, warm or spin. |
| `particle_classes` | `filter`, `limit` (60) | Module classes with readable names, sections and help. |
| `particle_class` | `class` | A class's fields: key, type, default, range and enum options. [classes.md](../particles/classes.md) is generated from these two tools. |
| `particle_add_child` | `system`, `mode`, `path` | `new` makes a blank sprite child, `link` references a game system read-only, `fork` copies a game system and its children into the effect. |
| `particle_fork` | `system` | Makes a linked game system editable by copying it and its children. |
| `particle_control_point` | `cp`, `x`, `y`, `z`, `motion` | Places control point 0 to 7 and sets its motion: still, orbit, sway or line. |
| `particle_simulate` | `seconds` (1), `stop` | Runs the effect and reports live particles per system, their bounds and module costs. `stop` ends emission at that time so end caps run. |
| `particle_checks` | | Systems that emit or draw nothing, missing textures or children, modules the preview does not simulate. |
| `particle_undo`, `particle_redo`, `particle_history` | | The edit history. |
| `particle_save` | `folder`, `vpk` | Writes every editable system as `.vpcf` and `.vpcf_c` under `folder`, keeping game paths, or one `.vpk` when `vpk` is true. Linked game systems are not written. |
| `particle_verify` | `folder` | Reopens what `particle_save` wrote, from `.vpcf` and from `.vpcf_c`, and compares each system with the edited effect. |

## Material tools

These need no binary either. Start with `material_archive`, then `material_open` or `material_new`. Parameters are addressed by name, as `material_show` lists them.

| Tool | Arguments | What it does |
| --- | --- | --- |
| `material_archive` | `path` | Opens a Source 2 archive such as `pak01_dir.vpk`. |
| `material_list` | `filter`, `limit` (100) | Materials in the archive with their shaders. The filter matches the path or the shader name. |
| `material_open` | `path` | A game path such as `materials/models/weapons/customization/paints/vmats/aa_fade.vmat`, or a `.vmat_c` file on disk. |
| `material_new` | `template`, `name`, `color` | A new material under `materials/custom/` forked from a game material: `chams_xqz`, `chams_flat`, `chams_glow`, `chams_lit`, `map_surface` or `weapon_finish`. `color` sets `g_vColorTint`. |
| `material_show` | | The game path, shader and every parameter with its kind and value. |
| `material_set` | `name`, `value` | Sets a parameter. Numbers take a number or a sum, vectors up to four space-separated numbers, textures a texture game path. |
| `material_add` | `name`, `value`, `kind` | Adds a parameter the material lacks, such as `F_DISABLE_Z_BUFFERING`, sorted into its list. The kind comes from the name prefix (`F_`, `g_n`, `g_b` integers, `g_fl` floats, `g_v` vectors) unless given. |
| `material_shader` | `name` | Changes the shader, such as `csgo_unlitgeneric.vfx`. |
| `material_rename` | `path` | Saves the material under a new game path instead of replacing the original. |
| `material_undo`, `material_redo`, `material_history` | | The edit history. |
| `material_save` | `folder` | Writes the `.vmat_c` under `folder`, keeping its game path, then reloads and compares it. |
| `material_verify` | `folder` | Reopens what `material_save` wrote and compares every block. |
| `material_texture` | `png`, `path`, `folder`, `format` (`bc7`), `data`, `param` | Writes a PNG as a compiled texture (`.vtex_c`) at the game path under `folder`, with a full mip chain, reads it back and reports the PSNR. `format` is `bc7`, `rgba8888`, `bgra8888`, `dxt1` or `dxt5`; `data` set to `true` filters mips in plain values for normal and data maps. `param` points an existing texture parameter of the open material, such as `g_tColor`, at the new texture as one undo step. |

## Model tools

Start with `model_archive`, then `model_open`. `model_outline` numbers every row, and the other tools take those numbers.

| Tool | Arguments | What it does |
| --- | --- | --- |
| `model_archive` | `path` | Opens a Source 2 archive such as `pak01_dir.vpk`. |
| `model_list` | `filter`, `limit` (100) | Models in the archive. |
| `model_open` | `path` | A game path such as `weapons/models/ak47/weapon_rif_ak47.vmdl`, or a `.vmdl_c` file on disk. |
| `model_outline` | `kind`, `filter` | Numbered rows: meshes, materials, body groups, LODs, bones, attachments, hitbox sets, hitboxes, physics parts, animations and sequences. |
| `model_fields` | `row` | Every field under a row as dotted paths, such as `m_vMaxBounds.2 = 1.547`. |
| `model_set` | `row`, `field`, `value` | Sets a field. The first path part is searched for under the row; later parts are child keys or array positions. Numbers take a number or a sum. |
| `model_stats` | | Vertices, triangles, draw parts, bones, LODs, mesh and material groups, blocks. |
| `model_bones` | `filter` | Every bone with its index, parent and bind position, its position in model units and its own X, Y and Z axes in model space (the axes `model_key` rotates about). |
| `model_undo`, `model_redo`, `model_history` | | The edit history. |
| `model_save` | `folder` | Writes the `.vmdl_c` under `folder` at its game path, then reloads and compares every block. |
| `model_verify` | `folder` | Reopens what `model_save` wrote and compares it. |
| `model_animations` | `filter` | Clips with frame count, rate, and whether they loop or are delta clips. |
| `model_pose` | `clip`, `frame`, `filter` | Plays a clip paused at a frame and returns every bone's animated world position. An empty clip returns to the bind pose. |
| `model_game_clips` | `filter`, `limit` (40) | Standalone `.vnmclip` clips whose skeleton shares bones with the open model. |
| `model_game_clip` | `path`, `frame`, `filter` | Plays a `.vnmclip` on the model, with tracks mapped to bones by name, paused at a frame, and returns the animated bone positions. |
| `model_effect` | `row`, `path` | Plays a particle system with control point 0 on an attachment row, and reports how many particles it reaches and where they are. An empty path stops it. |
| `model_fit_hitbox` | `row` | Fits a hitbox to the vertices weighted to its bone. Boxes take the bounds; capsules run along the longest side. |
| `model_transform_mesh` | `mesh`, `x`, `y`, `z`, `scale` (1) | Moves and scales one mesh about its bounds center, in Source units. One undo step. |
| `model_select` | `rule`, `value`, `add` | Selects vertices: `mesh` (mesh number), `above` or `below` (a height), `grow` or `clear`. Returns the count. |
| `model_move_selection` | `x`, `y`, `z`, `scale` (1) | Moves and scales the selected vertices about their center. |
| `model_delete_faces` | | Deletes the faces whose three corners are all selected. |
| `model_bind_vertices` | `bone` | Binds the selected vertices fully to a bone, adding it to the mesh's remapping table when needed. |
| `model_bone_weights` | `limit` (40) | Vertex count and summed weight per bone, largest first. |
| `model_ik` | `bone`, `x`, `y`, `z`, `mode` (`two_bone`), `chain`, `attachment` | Two-bone IK, `look_at`, or `aim` (a chain of bones turned until the axis from an attachment points at the target) toward a target, shown on the skinned mesh. |
| `model_graph` | `path` | Opens a `.vnmgraph`, evaluates it and plays the clip it reaches. Returns the parameters and the active node chain. |
| `model_graph_set` | `parameter`, `value` | Sets a graph parameter, evaluates again and plays the new clip. |
| `model_clip_rotate` | `bone`, `x`, `y`, `z`, `degrees` | Rotates a bone about an axis on every frame of the playing game clip. |
| `model_clip_save` | `folder` | Saves the playing clip as `.vnmclip_c` and compares every frame after a reload. |
| `model_transform_physics` | `row`, `x`, `y`, `z`, `scale` (1) | Moves and scales a physics part: hulls with their planes, spheres and capsules. |
| `model_buffers` | | Every vertex and index buffer with count, stride, compression, stored size and the size of Plumb's meshopt encoding, each checked to decode back exactly. |
| `model_rename_bone` | `bone`, `name` | Renames a bone in every block that names it, recomputing physics name hashes. |
| `model_add_bone` | `name`, `parent`, `x`, `y`, `z`, `rx`, `ry`, `rz` | Adds a bone under a parent at a local offset and rotation (degrees). |
| `model_reparent_bone` | `bone`, `parent` | Moves a bone under a new parent, keeping its world pose. |
| `model_remove_bone` | `bone` | Removes a bone nothing uses; says what blocks it otherwise. |
| `model_bind_pose` | `bone`, `x`, `y`, `z`, `rx`, `ry`, `rz` | Sets a bone's bind pose and updates the inverse bind matrices below it. |
| `model_attachment` | `name`, `bone`, `x`, `y`, `z` | Adds an attachment on a bone, or moves an existing one. |
| `model_export_gltf` | `path` | Writes the open model as `.glb`: LOD 0, skin, bone names, animations. |
| `model_import_gltf` | `path` | Reads a `.glb` with the model's vertices and takes its positions, as one undo step. |
| `model_key` | `bone`, `frame`, `rx`, `ry`, `rz`, `tx`, `ty`, `tz`, `op` (`set`) | Keys a bone's rotation and translation on the playing game clip, or clears keys (`op` = `clear`). |
| `model_keys` | | The keyed bones and their key frames. |
| `model_diff` | | Every field and raw block that differs from the model as it was opened. |
| `model_checks` | | Problems in the open model: missing bones, uneven weights, empty hitboxes, missing materials, broken joints. |
| `model_autosave` | `op` (save or restore), `path` | Writes the model as an autosave now, or reopens one at its game path. |
| `model_ab` | `op` (mark, swap or clear) | A/B compare between the model and a marked state, each with its own undo history. |
| `model_export_file` | `path` | Exports the model as `.glb`, `.obj` (Y-up) or `.smd` (Source axes, skeleton and weights). |
| `model_import_file` | `path` | Imports vertex positions from a `.glb`, `.obj` or `.smd` as one undo step. `model_export_file` also writes `.dmx`. |
| `model_new` | `template` (prop, character, weapon, knife, chicken, hostage), `path` | Opens the template's game model and forks it to the new game path. |
| `model_preset` | `op` (save or apply), `path` | Saves the model's hitboxes, attachments and joint limits as a preset file, or applies one as one undo step. |
| `model_decimate` | `keep`, `mesh` | Quadric decimation to the share of triangles, seams and open edges locked; reports the error in units. |
| `model_subdivide` | `mesh`, `call`, `levels` | Loop subdivision of one draw call, one to three levels; seams welded, open edges kept as creases, UVs and skin weights interpolated, normals recomputed. |
| `model_sculpt` | `brush`, `points`, `radius`, `strength`, `mirror`, `delta`, `subtract`, `mesh`, `call` | One sculpt stroke: draw, clay, inflate, blob, smooth, flatten, scrape, pinch, crease, grab or layer, on front faces with a smooth falloff; seams welded, normals recomputed. |
| `model_view` | `mode` | Viewport mode: lit, albedo, normals, uv, clay or wireframe. |
| `model_geometry` | `op`, `amount`, `depth` | Extrude, inset, bevel, split, weld, mirror, bridge, flip or normals on the selected vertices as one undo step; new vertices get recomputed normals and become the selection. |
| `model_brush` | `bone`, `vertex`, `radius`, `strength`, `subtract` | One weight brush dab around a vertex with a smooth falloff, as one undo step. |
| `model_import_mesh` | `path`, `mesh`, `call`, `skeleton` | Imports new geometry from a `.glb`, `.obj`, `.smd` or `.dmx` into a draw call, adding the file's missing bones. |
| `model_physics_mesh` | `row`, `from` | Rebuilds a physics mesh's tree, or builds the mesh from the selected faces. |
| `model_root_motion` | `op` (report, scale, offset, flatten), `x`, `y`, `z` | Reports or edits the game clip's root motion, recomputing delta and velocities. |
| `model_events` | `op` (list, add, move, remove), `index`, `id`, `start`, `duration` | Lists or edits the game clip's events; times are fractions of the clip. |
| `model_clip_file` | `op` (export, import), `path`, `folder` | Exports the game clip as an SMD, glTF (`.glb`) or DMX animation, or imports one by bone name into a new `.vnmclip_c`. |
| `model_uv` | `op` (show, unwrap, off), `mesh`, `call`, `margin` | UV pane, and box-projection unwrap with split seams and shelf packing. |
| `model_graph_edit` | `op` (fields, text, set, resource, save), `node`, `field`, `value`, `index`, `folder` | Lists and edits graph node fields, prints a node as KV3, swaps clips, and saves `.vnmgraph_c`. |
| `model_curve` | `bone`, `op` (report, set, show, off), `frame`, `channel`, `degrees` | Reports a bone's rotation curves, keys one channel, or opens and closes the curve pane. |
| `model_onion` | `step`, `count` | Onion skin: ghost poses step frames apart, count each way; step 0 turns it off. |
| `model_companion` | `op` (add, list or clear), `path`, `attach` | Shows other models with the open one, following its bones by name or riding on one bone. |
| `model_viewmodel` | `action`, `extra` | With a weapon path, opens the first-person arms with the weapon and a glove; with fire, reload, draw, inspect or idle, plays that viewmodel clip, fire with a muzzle flash. |
| `model_render` | `path`, `width`, `height`, `samples`, `bounces`, `frames`, `first`, `step`, `yaw`, `pitch`, `zoom`, `turn`, `field`, `exposure`, `theme`, `animate`, `finishes` | Renders the model with Plumb's path tracer in a studio: one PNG, numbered PNGs, or an MP4 turntable or clip. |
| `model_body` | `spec`, `mesh`, `call`, `only`, `margin` | Builds a skinned body mesh from shapes on the skeleton, imports it into a draw call and unwraps its UVs. |
| `model_paint` | `spec`, `mesh`, `call`, `size`, `fresh` | Paints a draw call's texture in 3D with fills, bone regions, shapes, projected decals, patterns, grime and baked occlusion. |
| `model_blend_clip` | `path`, `weight`, `mode` (override, additive), `mask`, `folder` | Blends or layers another clip of the same skeleton into the game clip, optionally on one bone's subtree, and bakes it. |
| `model_save_vpk` | `path` | Packs the model, and the edited game clip, into a VPK at their game paths. |
| `model_export_vmdl` | `folder` | Writes the model as ModelDoc-style `.vmdl` source with its mesh and animations in a `.glb` beside it. |
| `model_fork` | `path` | Gives the open model a new game path, so saves never touch the original. |
| `model_turntable` | `path`, `frames` (72) | Turns the camera once around the model and writes 640×360 PNG frames to a folder or an `.mp4`. |
| `model_camera` | `mode`, `fov` (68), `x`, `y`, `z` | Switches the viewport to the viewmodel camera at the given eye point, or back to the orbit camera. |
| `model_new_clip` | `frames`, `fps` (30) | Starts a new clip for the model's skeleton in the reference pose, ready for keys. |
| `model_retarget` | `template`, `folder` | Bakes the playing game clip onto the skeleton of the template clip and writes it as a new `.vnmclip_c`. |
| `model_joints` | | Every physics joint with its bones, limits and anchor. |
| `model_joint` | `op`, `index`, `body1`, `body2`, `swing`, `twist_min`, `twist_max` | `limits`, `add` or `remove` a physics joint; angles in degrees. |
| `model_ragdoll` | `seconds` (2) | Simulates the joints as a ragdoll and poses the skinned mesh with the result. |
| `model_hull` | `row`, `from` (`part`) | Rebuilds a physics part's hulls with Plumb's quickhull, or replaces its first hull with the hull of the selected vertices (`from` = `selection`). |
| `model_weights` | `op`, `bone`, `amount` (0.25), `mesh` (0) | Edits the selected vertices' weights: `add`, `subtract`, `set`, `smooth`, `normalize`, `mirror`, `auto` or `transfer`. |

## Example: a longer AK-47 hitbox

```
model_archive    path = C:\...\game\csgo\pak01_dir.vpk
model_open       path = weapons/models/ak47/weapon_rif_ak47.vmdl
model_outline    kind = hitbox
model_fields     row = 41
model_set        row = 41, field = m_vMaxBounds.2, value = 8*2
model_save       folder = C:\mods
```

## Example: red chams

Asking the assistant "make red chams that show through walls and save them to C:\mods" leads to calls like these:

```
material_archive        path = C:\...\game\csgo\pak01_dir.vpk
material_new            template = chams_xqz, name = red_xqz, color = 1 0 0 1
material_set            name = g_vColorTint, value = 1 0.1 0.1 1
material_save           folder = C:\mods
```

The result is `C:\mods\materials\custom\red_xqz.vmat_c`, forked from the game's own glow material with depth testing turned off.

## Example: a faster grenade explosion

Asking the assistant "make the HE grenade explosion twice as fast and save it to C:\mods" leads to calls like these:

```
particle_archive        path = C:\...\game\csgo\pak01_dir.vpk
particle_open           path = particles/explosions_fx/explosion_hegrenade_brief.vpcf
particle_effect
particle_fork           system = 3
particle_module         system = 3, module = 1
particle_set            system = 3, module = 1, key = m_flEmitRate, value = 80
particle_simulate       seconds = 2
particle_checks
particle_save           folder = C:\mods
particle_verify         folder = C:\mods
```

Linked game systems must be forked before they can be edited; `particle_set` on a linked system says so. Copy the saved folder into the game's `csgo` folder, or pack it with `vpk = true`, to use it in game.

## Example: naming a function

```
open_binary       path = C:\samples\app.exe
query_functions   query = calls CreateFileW and not thunk
decompile         function = 140012A40
rename            address = 140012A40, name = open_log_file
set_note          function = open_log_file, text = Opens or creates the log beside the executable
save_project
```

## Troubleshooting

- **The client shows no tools.** Check the server by hand. `Plumb.exe` is a windowed program, so give it its input from a file instead of typing into a console:

  ```powershell
  '{"jsonrpc":"2.0","id":1,"method":"tools/list"}' | Set-Content requests.txt -Encoding ascii
  Start-Process C:\tools\plumb\Plumb.exe -ArgumentList --mcp -RedirectStandardInput requests.txt -RedirectStandardOutput tools.txt -Wait
  ```

  `tools.txt` should hold the JSON tool list: the binary tools, 24 starting with `particle_`, 55 starting with `model_` and 15 starting with `material_`. If it does, check the path in the client's config; backslashes in JSON must be doubled.
- **Only the binary tools appear.** The `plugins` folder is not next to `Plumb.exe`. Copy the whole release folder, not just the executable.
- **"No archive is open"**. Call `particle_archive` first, with the full path to `pak01_dir.vpk`.
- **Textures draw as soft round sprites.** That part of the archive (`pak01_NNN.vpk`) is not on disk. Effects still edit and save correctly.
