# Model Editor
- matching the game's exact orthographic coverage for physics meshes; writing the 93 hulls whose true hull needs more than 255 half-edges exactly (the format cannot hold them; they are written as support-point approximations); one morph mesh whose grid is full.
| `--model-sculpt-all <pak01_dir.vpk> --model-out <report>` | Every 10th model's first draw call, 1,359 calls, gets one stroke of each of the 11 brushes centred on one of its vertices with a radius of 8% of its size: no vertex outside the brush moves, welded seams stay closed, draw, clay, inflate, blob and layer move the surface outward, crease cuts inward, smooth moves every vertex toward its neighbours' average, grab moves its centre exactly by the delta, the model reloads identically, and all 14,399 strokes undo exactly (952,449 vertex moves). |
# Model Editor
- matching the game's exact orthographic coverage for physics meshes; writing the 93 hulls whose true hull needs more than 255 half-edges exactly (the format cannot hold them; they are written as support-point approximations); one morph mesh whose grid is full.
| `--model-subdivide-all <pak01_dir.vpk> --model-out <report>` | Every model's first plain draw call of up to 40,000 triangles is subdivided once: 13,989 of 13,989 pass with four times the triangles (17.0 million to 68.2 million), every vertex inside the original bounds, no open edge beyond the split of each original one (2.3 million open edges), an identical reload and an exact undo. In 432 calls a split open edge lands on a vertex of another piece (a T-junction) and closes. |
# Model Editor

The Model Editor is a plugin for opening, inspecting and editing Counter-Strike 2 models (`.vmdl_c`). It edits the compiled model directly: every resource block is kept, edited blocks are rewritten, and a saved model reloads with identical blocks.

## Setup

1. Load the VPK Browser and the Model Editor from the Plugins tab. The Particle Editor and Material Editor are optional.
2. Open `game\csgo\pak01_dir.vpk` in the VPK Browser.
3. Pick a `.vmdl_c` and press the pencil button in its toolbar, or open the Model Editor tab with Ctrl+Alt+M.

Most CS2 agent models (`characters/models/ctm_*`, `tm_*`) in `pak01` are 24-vertex placeholder cubes. Weapons, props and creatures such as the chicken are full models.

## Window

- **Outliner** (left): meshes with vertex counts, materials, body groups, LODs, the bone tree, attachments, hitbox sets and their hitboxes, physics parts, animations and sequences. Groups fold.
- **Viewport** (middle): the model with its textures. Drag to orbit, Shift-drag to pan, scroll to zoom. Bones draw as lines and dots, the picked bone and attachment are highlighted, and the hitboxes of the picked set draw as boxes and capsules on their bones. Buttons in the top left turn bones and hitboxes off.
- **Inspector** (right): the picked item's fields. Click any number, text or flag to change it. Numbers take sums such as `8*2`. Bones show their columns from the skeleton arrays.
- **History** (below the inspector): one step per edit. Click a step to go back to it, or use Ctrl+Z and Ctrl+Y.
- **Save** (header): a folder field and a save button. The model is written as `.vmdl_c` under the folder at its game path, then read back and compared block by block.

## Hitboxes

Hitbox bounds are stored in Source's Z-up bone space, and the editor converts them for drawing. A hitbox's fit button (also `modelfit` and `model_fit_hitbox`) sizes it to the vertices whose strongest weight is its bone. If no vertex has that bone as its strongest weight, it uses every vertex the bone touches. Boxes take the bounds; capsules run along the longest side with the radius of the widest cross side. Bones that no vertex is weighted to are refused. Each fit is one undo step.

## Moving and scaling meshes

Picking a mesh shows a field taking x, y and z offsets in Source units (Z up) and a uniform scale about the mesh's bounds center, for example `0 0 6 1.4`. The check button, Enter, `modelmove <mesh> <x> <y> <z> <scale>` or `model_transform_mesh` applies it. Edited buffers that were meshopt-compressed are compressed again with Plumb's own meshopt encoder, so they stay near their original size; zstd is dropped. For `MVTX` meshes the flags in `CTRL` are updated, and for packed `MBUF` meshes the new payload is appended and the buffer descriptor repointed. Undo restores the exact original bytes. Bounds in the model data are not updated yet.

## UV editor

`modeluv show <mesh> <call>` (or `model_uv`) opens a UV pane under the viewport. It shows the draw call's triangles in texture space, and the original seams show up as gaps between islands. `modeluv unwrap <mesh> <call> [<margin>]` makes new UVs as one undo step, with Plumb's own unwrapper (`assets/uv_unwrap`):

1. Faces are grouped into charts by their dominant axis (±X, ±Y, ±Z) and by connectivity.
2. Every vertex shared by two charts is split, through the same topology writer the geometry tools use, so each chart has its own seam.
3. Each chart is projected along its axis at one shared scale, so texel density stays even.
4. The charts are shelf-packed, tallest first, into the unit square with the given margin.

The status line reports the charts, seam vertices and the share of the square in use.

![The dust crate unwrapped into packed charts](../media/model-uv.png)

## LOD decimation

`modeldecimate <mesh or all> <keep>` (or `model_decimate`) cuts triangles for a lighter LOD with Plumb's own quadric decimation (`assets/decimate`). Each vertex carries the summed, area-weighted planes of its triangles. The cheapest half-edge collapse comes off a heap and merges a vertex into an existing neighbour, so vertex buffers stay as they are. Some vertices and collapses are protected:

- open edges and UV seams are locked, so no holes open;
- collapses that would flip a face are refused, and so are collapses that break the link condition (the two vertices may share only the two neighbours across their edge).

The removed triangles are then taken out of the index buffer, draw call by draw call: the call's index count shrinks and later calls in the same buffer move down (through the same `apply_topology` the geometry ops use). Calls split into meshlets or carrying morph targets keep them as degenerate triangles, which draw nothing. The status line reports triangles before and after, and the real error: the largest and mean distance from each removed vertex to the triangles that replace its fan. `modelview wireframe` (or `model_view`) shows the result; the modes are lit, albedo, normals, uv, clay and wireframe.

![The chicken decimated from 7,305 to 2,191 triangles in wireframe](../media/model-decimate.png)

## Subdivision surfaces

`modelsubdivide <mesh> <call> <levels>` (or `model_subdivide`) Loop-subdivides one draw call as one undo step, one to three levels. Every triangle becomes four: an edge point takes 3/8 of its two ends and 1/8 of the two opposite corners, and every vertex moves toward its neighbours by Loop's weight (3/16 with three neighbours, 3/(8n) otherwise), so the surface smooths and gains density to sculpt or paint on. Vertices are welded by position first, so UV seams stay closed. Open and non-manifold edges are creases: their points stay on the straight edge, a vertex on two of them moves along the boundary, and a vertex on one or three or more stays put. New vertices interpolate the UVs and skin weights of the edge they split, keeping at most four bones that sum to one, and their normals and tangents are recomputed in the game's compressed format. The call gets fresh vertices, so other calls that share the buffer are untouched. Morph meshes and meshlet calls cannot take new vertices and are refused.

## Sculpting

`modelsculpt <brush> <radius> <strength> <mirror> <mesh> <call> <x y z ...>` (or `model_sculpt`) sculpts one draw call as one undo step. The stroke is a list of x y z centres in model units, each snapped to the nearest point of the surface within four radii and joined into dabs a quarter radius apart. A dab moves the position-welded vertices within the radius by a smooth (1 - (d/r)^2)^2 falloff, so UV seams never open, and only vertices facing the same way as the surface under the brush (front faces), so thin sheets are not pushed through from behind. Normals are refreshed after every dab and written back in the game's compressed format at the end.

| Brush | What it does |
| --- | --- |
| `draw` | Raises along the area's average normal. |
| `clay` | Builds up to a plane raised above the area, filling dips first. |
| `inflate` | Pushes every vertex along its own normal. |
| `blob` | Swells the area into a ball around the brush centre. |
| `smooth` | Moves every vertex toward the average of its neighbours (front and back). |
| `flatten` | Levels the area onto its average plane. |
| `scrape` | Levels only what sticks out above that plane. |
| `pinch` | Pulls the surface toward the stroke along it. |
| `crease` | Cuts a groove and pinches its sides in. |
| `grab` | Moves the area by a delta, fully at the centre. |
| `layer` | Raises to a fixed height once per stroke, however often it passes. |

`subtract` inverts the direction of any brush, and `mirror x|y|z` repeats every dab across that plane (for grab, with the delta mirrored too).

In the viewport, the hand button turns on sculpt mode. The inspector then shows the eleven brushes, the radius in pixels, the strength and the mirror axis; dragging on the mesh sculpts the draw call under the cursor live, Shift inverts the brush, grab follows the mouse in the view plane, and each drag is one undo step in the history. `modelsculptmode <on|off> [brush] [radius] [strength] [mirror]` sets the same from a script, and [captures/sculpt.txt](captures/sculpt.txt) subdivides the chicken twice and sculpts it:

![Sculpt mode on the twice-subdivided chicken, with the brush panel in the inspector and two strokes in the history](../media/model-sculpt.png)

![The same in the light theme](../media/model-sculpt-light.png)

## Mesh buffer compression

CS2 stores most vertex and index buffers meshopt-compressed. Plumb decodes them and encodes them again with its own encoders: vertex buffers as zigzag deltas per byte lane in 16-value groups (version 0, and version 1 with 8- or 16-bit delta channels picked per 4-byte column and a 0/1/2/4/8-bit or literal mode per lane), index buffers with the edge and vertex FIFOs (versions 0 and 1, matching the original buffer). Re-encoded triangles can come back rotated (b c a instead of a b c), which keeps their winding, as in the reference codec. `modelbuffers` (or `model_buffers`) lists every buffer of the open model with its element count, stride, compression, stored size and encoded size, and checks that each one decodes back exactly.

## Selecting and moving vertices

Ctrl-drag in the viewport draws a box and selects the vertices inside it; Ctrl+Shift adds to the selection. When the model is animating, the box uses the posed vertices. Selected vertices show as accent dots. While a selection exists, a panel at the top of the inspector shows the count, a grow button (adds every vertex sharing a triangle with the selection), a clear button and a move field (x y z in Source units, then a scale about the selection's center). Moving is one undo step. The minus button deletes every face whose three corners are all selected. Deleted triangles are collapsed in the index buffer, which is written again (meshopt-compressed if it was), so draw call ranges stay valid. Scripts and MCP select by rule: `modelselect mesh <n>`, `modelselect above <height>`, `modelselect below <height>`, `modelselect grow`, `modelselect clear`, `modelmovesel <x> <y> <z> <scale>` and `modeldeletefaces`, or `model_select`, `model_move_selection` and `model_delete_faces`.

## Geometry

The geometry row of the selection panel, `modelgeometry <op> [<amount>] [<depth>]` and `model_geometry` change the mesh's topology. A face counts as selected when all three of its corners are. Every operation is one undo step:

- **extrude** moves the selected faces outward by the amount in units and closes the sides with walls;
- **inset** pulls the border of the selected faces in by the fraction, with walls joining it to the old border;
- **bevel** insets by the fraction, then raises by the depth;
- **split** gives the selected faces their own vertices;
- **weld** merges selected vertices closer than the amount and drops triangles that collapse;
- **mirror** copies whole draw calls across axis 0, 1 or 2 with the winding reversed;
- **bridge** removes two separate groups of faces and joins their borders with a tube;
- **flip** reverses the winding of the selected faces;
- **normals** recomputes the smooth normals and tangents of the selected vertices.

Vertices that share a position, such as the two sides of a UV seam, move together and count as one when finding borders, so seams inside a selection do not open. New vertices copy every attribute (UVs, weights) from the vertex they come from and get recomputed normals, then become the selection, so extrudes chain. Plumb grows the vertex and index buffers (`assets/mesh_topology`). It writes the new element counts, shifts the start index of every later draw call that shares the index buffer, and updates the draw call's index count and vertex range and its scene object's bounds. A 16-bit index buffer becomes 32-bit when a new vertex needs it. No CS2 draw call uses meshlets, and edits to one are refused. Morphing meshes (223 draw calls on agents) store their morph targets as rectangles on a grid of `m_nWidth × m_nHeight` cells, with one cell per vertex numbered across all of the mesh's vertex buffers. Every grid in the game is large enough for its mesh's vertices. So new vertices can go at the end of the mesh's last buffer while the grid has room, where they take no morph deltas and leave the morph block untouched. Edits that would renumber vertices or overflow the grid are refused with that reason.

## Normals and tangents

CS2 packs a normal and a tangent into each vertex in one of two formats, and Plumb reads and writes both itself (`assets/normals`):

- **32-bit packed frame** (`R32_UINT`): 1 bit of tangent sign, 11 bits of tangent angle and 10 + 10 bits of an octahedral normal. The tangent angle turns around the normal from a basis built from the normal alone.
- **8-bit compressed pairs** (`R8G8B8A8`): two bytes per direction, each byte folding a sign into the top of a 7-bit value. The second byte of the tangent pair carries the bitangent sign.

Float normals are read as they are. `--model-normals-all` decodes every normal in the game against smooth normals Plumb builds from the triangles. The two compressed formats agree with the geometry as well as the uncompressed float normals do: mean dot products of 0.84 and 0.80 against 0.81. All 14.6 million packed and 10.2 million 8-bit normals encode back to the same normal and tangent. Packed normals on the octahedron's fold can come back with different bytes, which decode the same way. 11,191 stored 8-bit values (0.1%) are outside the format's own range, with both magnitudes summing past 63, so nothing can encode them.

Smooth normals average the face normals of every triangle at a position, so the two sides of a UV seam match. A face pointing the opposite way at the same position, as on double-sided glass, is left out. Recomputed tangents keep the stored tangent's direction, made perpendicular to the new normal, and its sign. Extrude, inset, bevel, mirror and bridge recompute the normals of the vertices they make, decimation recomputes every normal of the buffers it changes, and `modelgeometry normals` does it for the selection.

![The chicken's head and tail extruded 0.6 units, with the 1,974 new vertices selected and the geometry row in the selection panel](../media/model-geometry.png)

## Weight brush

With a bone picked in a skinned model, the pencil toggle in the viewport turns on the weight brush. Dragging paints that bone's weight with a 36-pixel brush, and Shift removes it. Each dab centres on the nearest camera-facing vertex under the cursor. It adds 0.08 times a smooth falloff, (1 − (d/r)²)², to every vertex within the brush's radius in units, and weights stay at four bones summing to one. The stroke shows live and becomes one undo step when the button is released. `model_brush` (bone, center vertex, radius, strength, subtract) does one dab from scripts.

## Skin weights

Picking a bone shows the vertices it moves as dots, more opaque where the weight is higher. CS2 characters often skin through `_ENV` helper bones; `model_bone_weights` lists the bones that actually carry weight. With vertices selected and a bone picked, the person button in the selection panel binds those vertices fully to that bone (`modelbind <bone>`, `model_bind_vertices`). The vertex buffers' blend indices and weights are rewritten. If the bone is not yet in the mesh's slice of `m_remappingTable`, it is inserted there and the starts of later meshes shift. The edit covers both blocks and the buffers in one undo step.

## Skeleton

Picking a bone shows a bone panel above its fields:

- **Rename** (`modelrenamebone <bone> <name>`, `model_rename_bone`) replaces the name wherever a bone is named: the model skeleton, every mesh skeleton (bone and parent names), hitboxes, attachment influences, physics bodies and embedded animation channels. Physics bodies also store a MurmurHash2 of each lower-cased bone name (seed `0x31415926`; all 1,350 in the game match), so those hashes are recomputed.
- **Parent** (`modelreparent <bone> <parent>`, `model_reparent_bone`) moves the bone under another one and keeps its world pose by recomputing its local transform. The new parent has to come earlier in the skeleton and must not be below the bone. Mesh skeletons get the new parent name. `-` or an empty field means the root.
- **Bind pose** (`modelbindpose <bone> <x> <y> <z> [<rx> <ry> <rz>]`, `model_bind_pose`) sets the bone's local offset, and its rotation in degrees when given. The inverse bind matrices of the bone and every bone below it are recomputed from the skeleton, so the mesh stays where it is at rest. Across the game, 24,544 of 24,546 stored inverse bind matrices equal the ones Plumb computes.
- **Add** (`modeladdbone <name> <parent> <x> <y> <z> [<rx> <ry> <rz>]`, `model_add_bone`) appends a bone to every skeleton array, under a parent and at a local offset.
- **Remove** (`modelremovebone <bone>`, `model_remove_bone`) deletes a bone that no vertex is skinned to and no hitbox, attachment, physics body or mesh skeleton uses, and otherwise says which one does. Its children move to its parent and keep their world pose; later parent indices and the bone remapping table shift down.

Picking an attachment shows a field to move it on its bone (`modelattach <name> <bone> <x> <y> <z>`, `model_attachment`, which also adds a new attachment when the name is new). Every skeleton edit is one undo step across all the blocks it touches.

## Painting weights

With vertices selected, the selection panel has a weights row: an amount field and eight buttons. Add, subtract and set need a picked bone.

- **Add**, **subtract** and **set** change the picked bone's weight by or to the amount. The other bones scale to fill the rest; set keeps at most three of them so the bone ends at exactly the amount.
- **Smooth** blends each vertex with its triangle neighbors, the vertex itself counting twice.
- **Normalize** keeps the four strongest bones and makes them sum to one.
- **Mirror** copies from the vertex on the other side and swaps left and right bones by name (`_L`/`_R`, `_l`/`_r`, `Left`/`Right`). The mirror axis is the one along which the named left and right bones are furthest apart.
- **Auto** weights from the distance to each deforming bone (to the segment toward its children), using the four nearest.
- **Transfer** copies from the nearest vertex of another mesh, whose number goes in the field.

Weights are stored as four 8-bit values. Plumb rounds them so they always sum to exactly 255, and new bones go into the mesh's remapping table. Scripts use `modelweights <op> [<bone>] [<amount or mesh>]` and MCP uses `model_weights`. Each edit is one undo step.

## IK

`modelik <bone> <x> <y> <z>` (or `model_ik` with mode `two_bone`) bends the bone's parent and grandparent so the bone reaches the target, like a foot or hand. The bend stays in the chain's current plane, and both bone lengths are kept. Out-of-reach targets straighten the chain toward them. `modellookat <bone> <x> <y> <z>` (mode `look_at`) turns the bone so its forward axis points at the target, like a head. Targets are in Source units. Each solve starts from the current pose, animated or bind, and the result skins the mesh like an animation frame. Picking another animation or stopping returns to normal playback. The self-test checks reach, length keeping, straightening and look-at direction.

Aim IK (`modelaim <bone> <chain> <x> <y> <z> [<attachment>]`, or `model_ik` with mode `aim`) turns a chain of bones ending at the bone. A pass goes from the top of the chain down, and each bone turns by its share of the angle between the aim axis and the target, so the turn spreads along a spine or neck. The aim axis is the bone's forward axis, starting at an attachment such as a muzzle when one is given. Passes repeat until the error is under a hundred-thousandth of a radian. The status line reports how many degrees off it ends.

![The chicken's head and neck aimed at a point to the side](../media/model-aim.png)

## Physics shapes

The shield button, or picking a physics part, draws the model's collision shapes on their bones: convex hulls from their vertex and half-edge data, spheres and capsules. The picked part is highlighted. A hull whose half-edges do not pair up (each edge's twin must point back to it) is skipped rather than drawn wrong.

Picking a physics part shows the same move field as meshes: x y z in Source units, then a scale about the part's center (`modelmovephysics`, `model_transform_physics`). Convex hulls have their vertex positions, plane offsets (each plane n·p = d becomes n·p = s·d + n·k), bounds, centroid, radii, volume, surface area and orthographic areas updated. Spheres and capsules have their centers and radii updated. Triangle meshes have their vertices and the boxes of their tree moved and scaled, so the tree stays valid. The edit is one undo step.

## Physics triangle meshes

Mesh parts hold vertices, triangles and a bounding-volume tree of 32-byte nodes (`assets/phys_mesh`). Each node is a box (minimum, then maximum) with two words. In an inner node, the top two bits of the first word give the split axis, and the rest give the right child's distance from the node, with the left child next to it. In a leaf, the top bits are 3, the rest the triangle count, and the second word the first triangle. Every one of the game's 4,918 physics meshes checks under this reading: every triangle sits in exactly one leaf, inside every box above it.

The viewport draws mesh parts as triangle outlines (up to 20,000 triangles per mesh). `modelphysmesh <row> rebuild` (or `model_physics_mesh`) builds the tree again with Plumb's own builder: median splits on the longest axis of the triangle centers, four triangles per leaf. `modelphysmesh <row> selection` replaces the part's first mesh with the selected render faces in the part bone's space. Each is one undo step. The stored orthographic areas are multiples of 1/81, so they come from a 9×9 grid. Plumb's estimates (cell centers, cell overlap and box overlap) match a quarter of the game's values, so edits keep the stored values and only meshes built from a selection get the cell-center estimate.

## Rebuilding hulls

Plumb has its own convex hull builder (`assets/quickhull`): quickhull in double precision, coplanar triangles merged into polygon faces, and a convexity check. Faces that still overlap on one plane (quickhull can leave a sliver polygon inside a larger one) are merged into a single polygon: every corner of each must lie within 1e-5 of the scale of the other's plane and they must share an edge, and the new face is the 2D convex hull of their corners. Without this, overlapping faces were counted twice and the volume came out up to 66% too large. A hull that fails the check, with up to 160 points, is built again exactly by enumerating supporting planes. Flat point sets get a two-sided polygon. The writer (`assets/hull_write`) turns the hull into CS2's half-edge layout: vertices with one outgoing edge each, edges as 4 bytes (next, twin, origin, face) with twins in pairs, faces as one edge each, and planes as normal and offset. It also writes volume, surface area, centroid (the average of the vertices, as CS2 stores it), bounds and the maximum radius. The support-vertex map is cleared on rebuilt hulls.

With a physics part picked, the refresh button rebuilds all its hulls from their own vertices (`modelhull`, `model_hull`). The shield button replaces the part's first hull with the hull of the selected mesh vertices, taken into the part bone's space (`modelhull selection`, `model_hull` with `from` = `selection`). A hull over the format's limit of 255 half-edges is reduced to the extreme points in 40 directions. Each rebuild is one undo step.

Before writing, faces are wound to agree with their outward planes, and then with their neighbours, starting from the largest face, so sliver faces whose plane normal is unreliable are not flipped. A vertex that lies on another face's edge is inserted into that edge, and an edge that still has no twin takes the chain of vertices its neighbours run along it, so half-edges can pair. A collinear corner is dropped only where it is collinear in every face that uses it. When the floating-point hull still does not close (near-flat debris where quickhull leaves overlapping or three-way faces), `build_exact_hull` builds it again exactly: the points are snapped to a 1/65536 grid, every orientation test is an exact 128-bit integer determinant, and exactly coplanar triangles are merged into one polygon from their boundary loop, so the faces always close and pair. The only hulls left that cannot be written exactly are the 93 whose true hull needs more than the format's 255 half-edges; `store_hull` writes the hull of their support points, retrying with fewer directions (40, 26, 17, 11, 7) until one fits.

## glTF, OBJ and SMD export and import

The package button by the save folder exports the open model, with its edits, as `<folder>\<model>.glb` (`modelexport <path>`, `model_export_gltf`). The file holds LOD 0 with positions, normals, UVs, materials by name, the skeleton as a glTF skin with each joint named after its bone, and every embedded animation. Plumb reads glTF binaries with its own reader (`assets/gltf_read`): accessors of every component type, strides, normalized weights, the node tree and skins.

The import button reads the `.glb` of the same name back (`modelimport <path>`, `model_import_gltf`). When the file has the model's vertices, as an export reshaped in Blender does, its positions replace the model's in every buffer as one undo step.

`modelexport` and `modelimport` (and `model_export_file`, `model_import_file`) pick the format by extension:

- `.obj` holds every vertex in model order with its normal and UV, Y-up like glTF, and LOD 0 faces grouped by part with `usemtl` set to the material path.
- `.smd` is Valve's text format in Source's Z-up axes: the bone list, the bind skeleton as local positions and Euler angles, and LOD 0 triangles with up to four weighted bones per corner.

- `.dmx` is a keyvalues2 DMX `DmeModel`: joints with local transforms and children, one `DmeMesh` whose vertex data holds positions, normals, UVs and four blend weights per vertex, and one face set per part.

Plumb writes and reads them all itself (`assets/obj_io`, `assets/smd_io`, `assets/dmx`). An import into the existing vertices must have the model's vertices (`.obj`) or its LOD 0 triangles in the exported order (`.smd`). Positions within text rounding of the current ones keep their exact values, so an unchanged file moves nothing.

## Importing new meshes

`modelimportmesh <path> [<mesh>] [<call>] [noskeleton]` (or `model_import_mesh`) brings new geometry from a `.glb`, `.obj`, `.smd` or `.dmx` into a draw call, as one undo step:

1. The file becomes one list of vertices, each with a position, normal, UV and up to four weighted bones (`assets/mesh_import`). `.obj` corners with the same position, normal and UV share a vertex, and DMX polygons are split into fans.
2. The vertices are appended to the draw call's vertex buffer, each starting as a copy of the call's first vertex so every attribute in the layout has a value. Position, UV (in the buffer's float, half or 16-bit format) and normal and tangent (in the buffer's compressed format, or recomputed from the triangles when the file has none) are then written.
3. The file's triangles replace the call's. Index counts, vertex ranges, bounds and later draw calls are updated as for topology edits.
4. Bones are matched by name. Unless `noskeleton` is given, bones the model lacks are added under their parent at the file's bind position. Weights keep the four strongest bones, are rounded to sum to exactly 255, and go through the mesh's bone remapping table.

DMX is read in both encodings. keyvalues2 text is parsed with element references by id. Binary DMX versions 1 to 5 are read: the string table, element headers, and attributes of all 14 types and their arrays. Plumb writes keyvalues2 for export, and binary 5 for its own round trip. CS2's game files contain no DMX, so the reader is checked against Plumb's writer only.

## Joints and ragdolls

Physics joints join two physics bodies, numbered as in the physics block's bone names. Each joint has a type, two frames (offset, then rotation; each frame places the joint's anchor in its body's bone space), and swing and twist limits. `model_joints` lists them with their bones, limits in degrees and anchor. For 1,124 of the game's 1,134 joints, both frames put the anchor at the same place within 0.05 units. Physics bone names can differ in case from the skeleton (`leg_upper_l` against `leg_upper_L`), so bones are matched without case as a fallback.

`modeljoint limits <joint> <swing> <twist min> <twist max>` (degrees), `modeljoint add <body1> <body2>` and `modeljoint remove <joint>` edit joints, as does `model_joint`. A new joint copies the first joint's settings, takes the second body's bone as its anchor, and gets a first frame placing that anchor in the first body's space.

`modelragdoll <seconds>` (or `model_ragdoll`) previews the model as a ragdoll. Every jointed body becomes a point that falls at 386 units/s² and lands on the ground at the model's lowest vertex. The points are stepped at 60 Hz with joint lengths, swing cones and the ground solved 12 times per step. Each body's bone is then turned toward its child body and the mesh is skinned by the result. A given time always gives the same pose. Twist is not simulated.

## Editing and saving clips

The playing game clip can be edited and saved. `modelcliprotate <bone> <x> <y> <z> <degrees>` (or `model_clip_rotate`) turns one bone about an axis in its parent space on every frame. Animated tracks are decoded, rotated and encoded again frame by frame; still tracks get a new constant rotation. The model shows the edited clip at once. `modelclipsave <folder>` (or `model_clip_save`) writes the clip as `.vnmclip_c` under the folder at its game path, then reloads it and compares every frame's track rotations. The clip encoder is the inverse of the decoder: smallest-three 48-bit rotations (the largest component's index goes in the top bits), and translation and scale quantized to 16 bits within each track's range.

## Keyframes and the dope sheet

With a game clip playing, `modelkey <bone> <frame> <rx> <ry> <rz> [<tx> <ty> <tz>]` (or `model_key`) sets a key on a bone, on top of the clip's own motion: a rotation in degrees and an optional translation in the parent's space. Rotations are interpolated with slerp and translations linearly, and they hold before the first key and after the last. After every change the clip is encoded again from an untouched copy, so keys stay editable and the clip shows them at once. `model_clip_save` writes the result. A bone that does not move in the clip is turned into an animated track first. The clip's compressed pose stream is laid out again (`assets/nm_layout`), and the new track flags, read offsets and frame offsets are written back. So any bone can be keyed, even in a clip with no motion. Translation keys widen the track's quantization range to fit the new values, and the range is written back too. `modelkey clear` (or `model_key` with op `clear`) removes keys, and `model_keys` lists them. Keyed bones appear in a dope sheet above the timeline, one row each with their keys and the playhead.

## New clips

`modelnewclip <frames> [<fps>]` (or `model_new_clip`) starts a clip from scratch for the model's skeleton. The playing game clip is the template, and every bone sits in the skeleton's reference pose, or the template's first frame where the reference does not match the tracks. All tracks start constant. Keys turn the bones they touch into animated tracks, and `modelclipsave` writes the clip as `new_clip.vnmclip_c` beside the template's game path.

## Root motion and events

`modelrootmotion [report|scale|offset|flatten] [<x> <y> <z>]` (or `model_root_motion`) works on the playing game clip's root motion:

- `scale` multiplies every frame's root translation per axis;
- `offset` adds a straight-line drift that reaches the given amount on the last frame;
- `flatten` drops the vertical motion.

The total delta and the average linear velocity are recomputed. Valve's linear velocity is the path length over the duration; Plumb's formula matches all 127 moving clips. For the average angular velocity, Plumb's summed yaw matches 80 of them. So the stored value is kept and scaled by how much the turning changed, which leaves it exact when only the translation changes.

`modelevent [list|add|move|remove] ...` (or `model_events`) lists and edits the clip's events. They are sound, particle, ID, orientation warp, material attribute, legacy and float curve events, 4,605 across 1,083 game clips. Times are fractions of the clip: `add <id> <start> <duration>` makes an ID event, `move <n> <start> <duration>` retimes one and `remove <n>` deletes one. The timeline shows each event as a tick above the scrub bar, with its duration as a thin line. `model_clip_save` writes the edited clip.

![Event ticks on the timeline of chick_feed01, with an added event spanning 0.6 to 0.75](../media/model-events.png)

## Curve editor

The curves button on the timeline opens a curve pane for the picked bone of the playing game clip. It plots the bone's rotation as X, Y and Z Euler angles in degrees, in Z·Y·X order and unwrapped so they don't jump at ±180. The bone's keys are marked with squares and the current frame with a line. Dragging a curve up or down at a frame keys that channel to the new value and keeps the other two. The key is the rotation that takes the original clip pose to the dragged angles, so the baked clip reaches exactly that value. `modelcurve <bone> [<frame> <channel> <degrees>]` and `model_curve` show, report and set curves from scripts.

![Curve editor for neck_1 with keys at frames 60 and 120](../media/model-curves.png)

## Onion skin

While a clip plays or is paused, the clock button in the viewport corner turns on onion skin: ghost skeletons of the poses before (grey) and after (accent) the current frame. `modelonion <step> [<count>]` (or `model_onion`) sets how many frames apart they are and how many there are each way, up to 4. Looping clips wrap around, and one-shot clips stop at their ends. Step 0 turns it off.

![Onion skin on chick_trick04, two poses each way 15 frames apart](../media/model-onion.png)

## Animation files

`modelclipfile export <path.smd>` (or `model_clip_file`) writes the playing game clip as a Valve SMD animation: the bone list, then one `time` block per frame with every bone's local position and Z·Y·X Euler angles in Source axes. Blender and other DCC tools read it. `modelclipfile import <path.smd> <folder>` reads an SMD animation with Plumb's reader and matches its bones to the clip's skeleton by name, keeping the reference pose on bones it lacks. It then encodes the result through the clip's own compression layout and writes `<clip>_import.vnmclip_c`, which `modelgameclip` plays.

A `.glb` path does the same through glTF 2.0. Export writes a skeleton of nodes (named after the bones, rest pose from the first frame, one skin listing them all) and one animation with a translation, rotation and scale channel per bone, keyed on every frame in Source axes. Import reads the first animation of any `.glb`, takes node rest poses from TRS or a matrix, and resamples LINEAR, STEP and CUBICSPLINE channels at the clip's frame rate from the first key time. Nodes then match bones by name, the same way as SMD.

A `.dmx` path uses Valve's DMX animation layout. Export writes keyvalues2 text: a `DmeModel` skeleton of `DmeJoint`s with local `DmeTransform`s, and a `DmeAnimationList` holding one `DmeChannelsClip` with its frame rate, a `DmeTimeFrame`, and a position and an orientation `DmeChannel` per joint (`DmeVector3Log` and `DmeQuaternionLog`, one layer each). Import reads keyvalues2 or binary DMX, takes the skeleton from the first `DmeModel` with a joint list, and follows each channel of the first `DmeChannelsClip` to its joint's transform. The logs are resampled at the clip's frame rate.

## Blending and layers

`modelblend <clip> <weight> <override|additive> <mask bone or -> <folder>` (or `model_blend_clip`) blends another clip of the same skeleton into the playing game clip. It bakes the result as `<clip>_blend.vnmclip_c` under the folder:

- **Override** slerps every bone toward the other clip by the weight, and moves translations and scale the same share.
- **Additive** adds the other clip's motion, measured against its own first frame, on top. Use it to layer a recoil or breathing clip onto a walk.
- **Mask bone** limits the blend to that bone and everything below it, the way an upper-body layer works.

The other clip is resampled to this clip's length. The baked clip goes through the same encoder as keys and retargeting.

## Retargeting

`modelretarget <template> <folder>` (or `model_retarget`) bakes the playing game clip, keys included, onto another skeleton. The template is any clip of the target skeleton. When the template carries several skeletons, as viewmodel clips do with the arms and the weapon, the one sharing the most bone names is used, so the AK-47's `reload_ak` retargets onto the M4A4 weapon skeleton through `idle_m4a4` (7 of 7 bones). Bones are matched by name without case. Rotations are copied, translations are scaled by the ratio of the two skeletons' reference bone lengths, and bones with no match keep the target's reference pose. The poses are written into a copy of the template as a new compressed stream (`build_nm_part`): tracks that do not change stay constant, the others get fitted ranges. The clip's frame count, duration, frame offsets and root motion frame count follow the source. The result is saved as `<template folder>/<source>_retargeted.vnmclip_c` under the folder and plays with `modelgameclip <file>`.

## Animation graphs

`modelgraph <path>` (or `model_graph`) opens a CS2 animation graph (`.vnmgraph_c`) for the model and shows a graph pane under the viewport. The left side lists the graph's control parameters with editable values (IDs as text, bools, floats). The right side shows the active node chain from the root to the clip it reaches, with the clip highlighted. Changing a parameter (in the pane, with `modelgraphset <parameter> <value>`, or with `model_graph_set`) evaluates the graph again and plays the newly reached clip on the model. For example, `action action_squat` moves the chicken's graph from its Idle state to Squat and plays `chick_squat_start`.

The evaluator handles layer blends (their base layer), state machines, states, parameterized and ID-based selectors, 1D blends (the source nearest the parameter in its blend range), and ID-comparison, bool, Not, And and Or conditions. A state machine starts in the first state whose entry condition holds. If none holds, it starts in its default state and takes the first transition out of it whose condition holds, so setting `action` to `action_reload` on the AK-47's viewmodel graph moves it from idle to `reload_ak`, and `action_deploy` to `draw_ak`. A state that reaches no clip falls back to the first state that does. Referenced graphs are loaded with the graph and evaluated with the parent's parameters matched by name, so `action_inspect` goes through `viewmodel_inspects.vnmgraph+ak47` to `lookat01_ak`. `model_graph_edit` with `text` and no node prints the graph's header: parameters, referenced graph slots and resources. Time and event conditions and layered additive blending are not evaluated yet.

### Editing and saving graphs

Clicking a node in the active chain picks it. A field list under the chain then shows its number, bool and string fields, one level into sub-objects (such as `m_transitionDuration.m_flValue`), as editable text fields. `model_graph_edit` with `text` prints the whole node as KV3, arrays included, such as a state machine's states and their transitions. Typing a value and pressing Enter changes the field in the graph's own KV3. The graph is rebuilt and evaluated again at once. `modelgraphedit resource <n> <clip>` (or `model_graph_edit` with `resource`) replaces a clip the graph plays. The save button in the pane header (`modelgraphedit save <folder>`) writes the graph as `.vnmgraph_c` at its game path and checks that it reloads identically.

![Editing the chicken graph's clip node](../media/model-graph-edit.png)

## Panes

The outliner, inspector, history and animation graph are dockable panes, built on the same dock layout as the Particle Editor. By default the outliner sits left, the inspector and history right, and the graph at the bottom while a graph is open. Each pane can be dragged by its header to any edge or beside another pane, with a preview of where it will land, and resized by the splitters between panes. The layout is saved per user as `model-layout.txt` in Plumb's settings folder. It is never read or written in capture, self-test, script or MCP runs.

## Model browser

With no model open, or after the library button in the header, the Model Editor lists every `.vmdl_c` in the open archive with a search field (`modelbrowse <filter>`). Each row shows a thumbnail, the file name and the game path, and clicking a row opens the model. Thumbnails are rendered one per frame for the rows in view. Each model is loaded, framed and drawn lit and textured at 128×128 through the editor's own scene, then box-filtered into a 64×64 cell of a 1024×1024 atlas with 256 cells reused in turn. They are kept for the session; they are not written to disk yet.

`modelfork <game path>` (or `model_fork`) gives the open model a new game path such as `models/mine/crate_red.vmdl`. Later saves write it there, so a game model can start a new one and the original file stays as it is.

## .vmdl source

`modelvmdl <folder>` (or `model_export_vmdl`) writes the open model as `.vmdl` source, KV3 text in the ModelDoc node layout, under the folder at its game path. It holds:

- a `RootNode` with a `RenderMeshList` pointing at a `.glb` of the mesh written beside it;
- a `MaterialGroupList` with the model's materials;
- an `AttachmentList` with each attachment's parent bone and offset;
- a `HitboxSetList` with boxes and capsules on their bones;
- a `BodyGroupList`;
- an `AnimationList` with one take per embedded clip from the same `.glb`.

## Diff

`modeldiff` (or `model_diff`) compares the open model with the file as it was opened. It lists every changed, added or removed field in each structured block by path, with old and new values, such as `DATA.m_modelSkeleton.m_boneName[7]: "head" → "chicken_head"`. Raw blocks such as mesh buffers are listed when their bytes changed. The status line shows the totals.

## Checks

`modelchecks` (or `model_checks`) looks for problems in the open model and lists one line per problem:

- names of bones the skeleton does not have, anywhere a bone is referenced;
- skin weights that do not sum to one;
- hitboxes with no size;
- materials that are not in the open archive;
- physics joints on bodies that do not exist;
- a model with no mesh the editor can read.

The status line shows the count.

## Templates

`modelnew <template> [<game path>]` (or `model_new`) starts a new model from a game model of the chosen kind. It opens that model and forks it to the new game path, so edits and saves never touch the game file:

- `prop`: a static crate prop with a hull and LODs;
- `character`: a skinned agent with hitboxes, ragdoll joints and body groups;
- `weapon`: the world AK-47 with its attachments;
- `knife`: the default CT knife;
- `chicken`: a small skinned animal with embedded animations;
- `hostage`: a skinned civilian.

## Presets

`modelpreset save <file>` (or `model_preset`) writes a rig preset of the open model to a text file, one line per item:

- `hitbox`: bone, box bounds and capsule radius;
- `attachment`: name, bone and offset;
- `joint`: the bones of its two physics bodies, swing limit and twist range.

`modelpreset apply <file>` applies everything that matches as one undo step. Hitboxes match by bone, case-insensitively and in order. Attachments match by name; a missing one is added when the model has its bone. Joints match by both body bones. Tuned hitboxes, sockets and ragdoll limits can be carried from one agent to its variants this way.

## Autosave

A minute after the last edit, the editor writes the open model to `model-autosave.vmdl_c` in the settings folder. The model's game path goes in `model-autosave.txt` beside it. `modelautosave [<file>]` (or `model_autosave` with `op` save) writes it now. `modelrestore [<file>]` (op restore) opens it again at its game path. Headless runs (captures, scripts, self-tests, MCP) never write the settings-folder file; give them an explicit file.

## A/B compare

The swap button left of the browser button, `modelab mark|swap|clear` and `model_ab` compare two states of the model. The first press marks the current state as B. Later presses swap the shown model with B, and the button stays highlighted while B is shown. Each side keeps its own undo history, so edits made after the mark can be undone on A, and B undoes back to where it was marked. Opening another model forgets B.

![A/B compare showing the marked state of the chicken](../media/model-ab.png)

## VPK output

`modelvpk <path.vpk>` (or `model_save_vpk`) packs the open model, and the edited game clip if there is one, into a VPK at their game paths, so the result mounts like game content. Plumb writes the VPK itself, as version 1 with the data inside the directory file. It opens the VPK again with its own reader before reporting. Game paths are kept whole: `agents/models/...` stays under `agents/`.

## Turntables

The video button by the save folder exports a 72-frame turntable as `turntable.mp4` into the folder. `modelturntable <folder or .mp4> [<frames>]` and `model_turntable` take any frame count up to 720. The camera turns once around the model at its current pitch and distance. Frames render at 640×360 without overlays and go to numbered PNG files or to an H.264 MP4 written by Plumb itself, as the Particle Editor does. The status line counts the frames and reports when the file is written.

## Studio renders

`modelrender <.png, .mp4 or folder> [key=value ...]` (or `model_render`) renders the open model offline with Plumb's own path tracer (`src/render/trace`):

- a binned-SAH triangle tree;
- GGX specular with a Lambert diffuse and a sheen term for cloth;
- three studio area lights (key, fill and rim), sampled directly with soft shadows;
- a few bounces of indirect light with Russian roulette;
- a floor that fades into a seamless backdrop;
- an edge-aware à-trous denoiser on the lighting divided by albedo;
- ACES filmic tone mapping with dither and a light vignette.

Game textures come from each material's colour map, and normal maps (`g_tNormal`, decoded as hemi-octahedral, two-channel or RGB like the viewport) bend the shading normal through a tangent frame built from each triangle's UVs. Alpha cuts holes only in materials flagged `F_ALPHA_TEST` or `F_TRANSLUCENT`. `focus` aims the camera at a share of the model's height, for close-ups such as a portrait. Companions on an attach bone ride it rigidly, even when the companion model is skinned (the karambit). `finishes` overrides roughness, metalness, sheen, tint and the texture for materials whose path contains a match (`knife|0.28|1|0;suit|0.6|0|0.5|ffffff|suit.png|suit_normal.png`, with `-` for no texture); an optional seventh field is a tangent-space RGB normal map PNG, such as one baked in Blender. A painted canvas (below) is used for its material.

One frame goes to a PNG. More frames go to numbered PNGs or to an MP4 through Plumb's H.264 writer. `turn` turns the camera over the frames for a turntable. `animate=true` renders the playing clip from `first` in steps of `step`. The camera, floor and framing are fixed from the first frame so animations do not jitter. For a skinned model, the floor sits at the bind pose's lowest point. Every core renders rows in parallel.

Keys:

- `width`, `height`, `samples`, `bounces` and `frames`;
- `yaw`, `pitch`, `zoom` and `field` (degrees) for the camera;
- `exposure`;
- `theme=dark|light`.

## Building bodies from the skeleton

`modelbody <spec.txt or lines;...> [mesh=] [call=] [only=1] [margin=]` (or `model_body`) builds a new skinned mesh around the open model's skeleton and imports it into a draw call as one undo step. A description lists shapes on bones, with offsets in model units (x forward, y left, z up) from the bone's bind position:

- `auto [scale]` fits a tapered capsule to every bone, from the median distance of the vertices it owns to the bone segment.
- `capsule`, `sphere`, `box`, `ellipsoid` and `ring` add shapes; `cut` before one subtracts it. A trailing number on a shape sets its own blend radius. `frame ux uy uz vx vy vz` after a box or ellipsoid turns it so its own x and y axes point along u and v, so muscles and straps can lie along a limb or across the chest; `mirror` mirrors the frame too.
- `scale` and `drop` adjust the auto shapes.
- `mirror` copies later shapes on `_L` or `_R` bones to the other side.
- `cell`, `blend`, `falloff` and `smooth` tune the mesh.

Shapes are joined with a smooth minimum into one distance field. Each shape only updates the grid cells inside its own bounds plus its blend radius, which gives the same field as evaluating every shape everywhere but lets a body of hundreds of shapes use a fine grid (up to 48 million cells). The field is meshed with surface nets, and every vertex is projected back onto the surface (within 0.005 units). Normals come from the field's gradient. Each vertex is weighted to the bones of its nearest shapes with an exponential falloff, at most four bones summing to one. Winding follows the model's own convention. `only` empties every other mesh after a successful import, and the new call's UVs are unwrapped. A morphing mesh cannot take new vertices (see Importing new meshes), so the body goes into a plain one.

## Painting textures

`modelpaint <spec.txt or lines;...> [mesh=] [call=] [size=] [fresh=1]` (or `model_paint`) paints a draw call's texture in 3D. Every texel of the call's UV layout is rasterized once with its point on the model, its normal and its strongest bone. Six rings of texels are then dilated so seams do not bleed.

Operations work in model units:

| Kind | Lines |
| --- | --- |
| Colour | `fill`, `bone` (with `name*` prefixes and `name+` children) |
| Shapes | `sphere`, `box`, `capsule`, `band x\|y\|z`, `plane` |
| Patterns | `pattern stripes\|diagonal\|hex\|dots\|chevron\|carbon\|camo\|noise` |
| Shading | `grime`, and `occlusion`, which bakes ambient occlusion by casting rays at the bind-pose mesh through the path tracer's tree on every core |
| Masks | `mask`, `mask add\|cut\|and`, `mask invert`, `mask none` limit later operations |
| Placement | `mirror` repeats shapes on the other side; `project x\|-x\|y\|-y\|z\|-z` flattens shapes along an axis and keeps only texels facing that way, so decals land on the surface without knowing its depth |
| Recolour | `base [opacity]` copies the material's own texture in; `tint rrggbb [contrast] [opacity]` recolours it by its luminance against the masked area's mean, so folds and stitching survive |
| Relief | `relief raise <depth>`, `relief groove <depth>` (along the mask's edge), `relief noise <scale> <depth>` and `relief pattern <kind> <scale> <width> <depth>` build a height map inside the mask. It becomes a tangent-space normal map, with slopes measured in model units between neighbouring texels, which `model_render` uses |
| Output | `save <file.png>` |

The canvas replaces the material's texture in the viewport and in `model_render`. `material_texture` (Material Editor) writes the saved image as a BC7 `.vtex_c` with mips for the game.

## Showcase recipes

[showcase](showcase) holds `redline.json` and `redline_paint.txt`, the MCP call list and paint description behind the Redline karambit in the main README. `@archive` in the call list stands for the path to `pak01_dir.vpk`; sent in order by any MCP client to `Plumb.exe --mcp`, it reproduces the Redline media in `docs/media/showcase` and writes the forked model and texture to `build/showcase`.

## Viewmodel camera

The camera button in the viewport corner switches to a viewmodel camera, as do `modelcamera viewmodel [<fov>]` and `model_camera`. It looks along +X from an eye point behind, beside and above the model origin (−18, −5, 3.5 in Source units by default, adjustable through `model_camera`). Its horizontal field of view defaults to 68 degrees, CS2's viewmodel field of view, converted to a vertical angle for 16:9. A weapon playing its viewmodel clips is seen roughly as in first person. Pressing the button again returns to the previous orbit view. For the full first-person view, with the arms carrying the weapon, use a viewmodel pair (next section).

## Companion models and viewmodels

Companion models are shown with the open model for display only, skinned by its animation and pose (`modelcompanion add <path> [<bone>]`, `modelcompanion list`, `modelcompanion clear`, or `model_companion`). Without a bone, the companion's bones follow the open model's bones by name. Bones it has that the model lacks follow their nearest named ancestor. With a bone, the whole companion rides rigidly on that bone. The open model is never changed, and up to four companions can be shown.

`modelviewmodel <weapon model> [<glove model>]` (or `model_viewmodel`) sets up a first-person view. It opens the first-person arms (`weapons/models/shared/arms/weapon_arms`), puts the weapon on the arms' `wpn` bone, and merges a glove onto the hands by bone name. `modelviewmodel fire|reload|draw|inspect|idle` then plays that clip from the weapon's viewmodel graph (`viewmodel_gun.vnmgraph+<weapon>`, which names clips such as `shoot1_ak` and `reload_ak`) on the arms. The weapon moves with the hands. `fire` also plays the first-person muzzle flash from the Particle Editor's effects on the weapon's muzzle attachment, where it follows the animated `wpn` bone. Another effect can be given after `fire`.

`--model-companion-all` checks every pairing in the game. All 11 gloves put 100% of their skin weight on bones the arms have, and the bind poses of the shared bones agree to 0.0001 units. All 81 weapon models sit on the `wpn` bone with every vertex weighted to it. All 18 agent variants share at least nine in ten bones with their base agent.

![The AK-47 firing in the hands of the first-person arms with sporty gloves, seen through the viewmodel camera](../media/model-viewmodel-pair.png)

## Edited models in the Particle Editor

While a model is open with edits, or forked to a new path, every tool that loads models through the VPK Browser gets the edited copy at its game path. That includes Particle Editor model particles and stand-ins. Below, the AK-47 is scaled 4x in the Model Editor and shows that way as the Particle Editor's stand-in (`captures/particle-standin.txt`).

![The Model Editor's 4x AK-47 as the Particle Editor stand-in](../media/model-particle-standin.png)

The same edited copy is drawn by Render Models. `captures/ak47-shell-model.vpcf` is the game's rifle shell-casing effect with its model list pointed at the AK-47. With the 4x AK-47 open in the Model Editor, every ejected shell is the scaled rifle (`captures/model-particle.txt`).

![A Render Models particle drawing the Model Editor's 4x AK-47](../media/model-particle-render.png)

## Particle effects on attachments

Picking an attachment shows a field for a particle system: a game path such as `particles/unified_weapon_fx/uweapon_muzzleflash_pist_fire.vpcf`, or a `.vpcf_c` saved by the Particle Editor. The effect loops in the viewport with control point 0 held on the attachment, and it follows the attachment while an animation plays. The effect loader is shared with the VPK Browser, so child systems load the same way.

## Animation

Picking an animation or sequence in the outliner plays it, with a timeline under the viewport:

- play and pause, stop (back to the bind pose), scrub by dragging, and speed from 0.05x to 4x;
- frames are sampled by number, so a given frame always gives the same pose;
- bones, hitboxes, attachments and effects follow the animated skeleton.

Standalone CS2 clips (`.vnmclip_c`, the animation-graph format) also play. `model_game_clips` or the `modelgameclip` command finds clips whose skeleton shares bones with the model and maps their tracks onto it by name. A clip with secondary skeletons (a viewmodel clip carries the weapon's skeleton) uses the part that matches best, so `weapon_rif_ak47.vmdl` plays `rifle_ak/draw_ak`, `reload_ak` and the inspect clips. Root bones keep their bind position.

## Script commands

| Command | What it does |
| --- | --- |
| `modelopen <game path>` | Opens a model from the open archive. |
| `modelpick [kind:]<name>` | Picks an outline row. Kinds: group, mesh, material, body, lod, bone, attachment, hitboxset, hitbox, physics, animation, sequence. |
| `modelset <field> <value>` | Sets a field under the picked row. |
| `modelfit` | Fits the picked hitbox. |
| `modeleffect <path>` | Plays an effect on the picked attachment; no path stops it. |
| `modelanim <clip>` | Plays an embedded clip; no name stops. |
| `modelgameclip <path>` | Plays a `.vnmclip`; no path stops. |
| `modelframe <n>` | Pauses on frame n. |
| `modelundo`, `modelredo` | Undo and redo. |
| `modelsave <folder>` | Saves and compares. |
| `modelbuffers` | Re-encodes every mesh buffer and shows the totals in the status line. |
| `modelrenamebone <bone> <name>` | Renames a bone everywhere. |
| `modeladdbone <name> <parent> <x> <y> <z> [<rx> <ry> <rz>]` | Adds a bone. |
| `modelreparent <bone> <parent>` | Moves a bone under another parent, world pose kept. |
| `modelremovebone <bone>` | Removes an unused bone. |
| `modelbindpose <bone> <x> <y> <z> [<rx> <ry> <rz>]` | Sets a bind pose. |
| `modelattach <name> <bone> <x> <y> <z>` | Adds or moves an attachment. |
| `modeljoint limits <joint> <swing> <twist min> <twist max>`, `modeljoint add <body1> <body2>`, `modeljoint remove <joint>` | Edits physics joints. |
| `modelkey <bone> <frame> <rx> <ry> <rz> [<tx> <ty> <tz>]`, `modelkey clear` | Keys a bone of the playing game clip, or clears all keys. |
| `modeldiff` | Compares the model with the file as opened. |
| `modelchecks` | Lists problems in the model. |
| `modelgeometry <op> [<amount>] [<depth>]` | Extrude, inset, bevel, split, weld, mirror, bridge, flip or normals on the selection. |
| `modelimportmesh <path> [<mesh>] [<call>] [noskeleton]` | Imports new geometry from a `.glb`, `.obj`, `.smd` or `.dmx` into a draw call. |
| `modelphysmesh <row> [rebuild or selection]` | Rebuilds a physics mesh's tree, or builds the mesh from the selected faces. |
| `modelcompanion add <path> [<bone>]`, `list`, `clear` | Shows other models with the open one, following its bones or riding on one bone. |
| `modelviewmodel <weapon> [<glove>]` | Opens the first-person arms with the weapon on `wpn` and a glove. |
| `modelviewmodel fire|reload|draw|inspect|idle [<effect>]` | Plays that viewmodel clip on the arms; fire adds a muzzle flash. |
| `modelautosave [<file>]`, `modelrestore [<file>]` | Writes an autosave now, or reopens one. |
| `modelab mark`, `modelab swap`, `modelab clear` | Marks, swaps to or forgets the B state. |
| `modelnew <template> [<game path>]` | Starts a new model from a template, forked to the game path. |
| `modelpreset save <file>`, `modelpreset apply <file>` | Saves the model's hitboxes as a preset, or applies one. |
| `modeldecimate <mesh or all> <keep>` | Decimates to the given share of triangles. |
| `modelsubdivide <mesh> <call> <levels>` | Loop-subdivides a draw call one to three levels. |
| `modelsculpt <brush> <radius> <strength> <mirror> <mesh> <call> <x y z ...>` | One sculpt stroke with any brush. |
| `modelsculptmode <on|off> [brush] [radius] [strength] [mirror]` | Turns viewport sculpt mode on or off and sets its brush. |
| `modelaim <bone> <chain> <x> <y> <z> [<attachment>]` | Aims a chain of bones at a point. |
| `modelrootmotion [report\|scale\|offset\|flatten] [<x> <y> <z>]` | Reports or edits the game clip's root motion. |
| `modelblend <clip> <weight> <override\|additive> <mask bone or -> <folder>` | Blends or layers another clip in and bakes it. |
| `modelcurve <bone>`, `modelcurve <bone> <frame> <channel> <degrees>`, `modelcurve off` | Shows a bone's curves, keys one channel, or closes the pane. |
| `modelgraphedit pick <node\|clip>`, `modelgraphedit set <node> <field> <value>`, `modelgraphedit resource <n> <clip>`, `modelgraphedit save <folder>` | Picks, edits and saves the open animation graph. |
| `modelclipfile export <path.smd\|.glb\|.dmx>`, `modelclipfile import <path.smd\|.glb\|.dmx> <folder>` | Exports the game clip as an SMD, glTF or DMX animation, or imports one into a new clip. |
| `modeluv show <mesh> <call>`, `modeluv unwrap <mesh> <call> [<margin>]`, `modeluv off` | Shows or unwraps a draw call's UVs. |
| `modelonion <step> [<count>]` | Shows ghost poses before and after the current frame; 0 turns it off. |
| `modelevent [list\|add\|move\|remove] ...` | Lists or edits the game clip's events. |
| `modelview <mode>` | Sets the viewport mode: lit, albedo, normals, uv, clay or wireframe. |
| `modelvpk <path.vpk>` | Packs the model and edited clip into a VPK at their game paths. |
| `modelvmdl <folder>` | Writes the model as `.vmdl` source with a `.glb` beside it. |
| `modelbrowse [<filter>]` | Shows the model browser. |
| `modelfork <game path>` | Gives the open model a new game path for saving. |
| `modelturntable <folder or .mp4> [<frames>]` | Exports a turntable as PNG frames or MP4. |
| `modelrender <.png, .mp4 or folder> [key=value ...]` | Renders stills, turntables or the playing clip with the path tracer. |
| `modelbody <spec> [mesh=] [call=] [only=1] [margin=]` | Builds a skinned body mesh from shapes on the skeleton and imports it into a draw call. |
| `modelpaint <spec> [mesh=] [call=] [size=] [fresh=1]` | Paints a draw call's texture in 3D. |
| `modelcamera viewmodel [<fov>]`, `modelcamera orbit` | Switches between the viewmodel camera and the orbit camera. |
| `modelnewclip <frames> [<fps>]` | Starts a new clip in the reference pose. |
| `modelretarget <template> <folder>` | Bakes the playing clip onto the template's skeleton as a new clip. |
| `modelexport <path>`, `modelimport <path>` | Exports the model as `.glb`, `.obj` or `.smd`, or imports vertex positions from one. |
| `modelragdoll <seconds>` | Shows the model as a ragdoll after that much simulated time. |
| `modelhull [selection]` | Rebuilds the picked physics part's hulls, or its first hull from the selected vertices. |
| `modelweights <op> [<bone>] [<amount or mesh>]` | Edits the selected vertices' weights: add, subtract, set, smooth, normalize, mirror, auto, transfer. |

The scripts in [captures](captures) produce the README screenshots: `open.txt`, `edit.txt`, `hitboxes.txt`, `effects.txt`, `animation.txt` and `gameclips.txt`.

## MCP

81 `model_` tools cover opening, the outline, fields, hitbox fitting, embedded and game clips, poses, effects, mesh and vertex edits, topology edits, UVs, bodies built from the skeleton, 3D texture painting, path-traced renders, selection, skin binding, weight painting, skeleton edits and attachments, IK, anim graphs, clip editing, keys, retargeting, physics, joints and ragdolls, mesh buffers, glTF, OBJ and SMD files, cameras and turntables, diff, checks, autosave, A/B compare, companions and viewmodels, presets, history and saving. [docs/mcp](../mcp/README.md#model-tools) lists their arguments.

## Gates

| Command | Result on Counter-Strike 2 |
| --- | --- |
| `--model-roundtrip <pak01_dir.vpk> --model-out <report>` | All 14,001 models load, save and reload with identical blocks and the same meshes. |
| `--model-edit-all <pak01_dir.vpk> --model-out <report> --model-work <folder>` | Every model gets a surface property, physics shape and bone sphere edit, is saved to disk and reloads identically: 14,001 of 14,001. |
| `--model-mesh-all <pak01_dir.vpk> --model-out <report> --model-work <folder>` | The first mesh of every model is moved, saved, reloaded identically, checked vertex by vertex and undone exactly. Then every other vertex of one buffer is moved alone, and every vertex is checked to have moved only if it was selected. Then all faces of one buffer are deleted, the drawn triangle count is checked, and the delete is undone. 13,992 of 13,992 models with a mesh pass (22.4 million vertices moved, 22.6 million faces deleted). |
| `--model-meshopt-all <pak01_dir.vpk> --model-out <report>` | Every meshopt-compressed buffer of every model is decoded, encoded again with Plumb's encoders in its original version and decoded back: 13,992 of 13,992 models (15,102 vertex buffers, 2,139 of them version 1, and 15,486 index buffers; 24.7 million vertices, 82.2 million indices). All vertices come back byte for byte and all triangles in the same rotation. The encoded buffers total 411.75 MB against 411.58 MB in the game files. |
| `--model-skeleton-all <pak01_dir.vpk> --model-out <report>` | In every model with a skeleton the last bone is renamed, a bone is added under the first and checked to sit where it was put, the last bone with a non-root parent is moved under the first bone with its world pose checked for it and everything below it, the first bone's bind pose is moved (stored inverse binds must still match), an attachment is added and moved, the added bone is removed, and the model saves, reloads identically and undoes exactly: 768 of 768 (11,302 bones, 3,838 names replaced, 324 reparented, 258 attachments added). |
| `--anim-keys-all <pak01_dir.vpk> --model-out <report>` | Every clip with more than one frame gets keys: rotation and translation keys on one bone at its first and last frame, a rotation key on another at its middle frame, and two different keys on a still bone, which makes it animated. Clips without motion are keyed on still bones. The clip is baked, and every frame of every track must equal the clip's own rotation times the slerped key and its translation plus the interpolated key, within one quantization step. Then the clip is saved and reloaded identically: 2,759 of 2,759 (239,511 frames, 17.8 million rotations, 53.4 million translation values, worst rotation gap 0.18 millionths). |
| `--model-vpk-all <pak01_dir.vpk> --model-out <report>` | Every 10th model, 1,401 files and 55 MB, is packed into one VPK by Plumb's writer, opened again by its reader, and every file is found at its game path with identical bytes: 1,401 of 1,401. |
| `--model-vmdl-all <pak01_dir.vpk> --model-out <report>` | Every model is written as `.vmdl` text and parsed back by Plumb's KV3 text reader. It must carry every attachment, hitbox, body group and animation of the model: 14,001 of 14,001 (2,324 attachments, 7,062 hitboxes, 1,055 body groups, 1,176 animations). The report also lists the 16 parent bones that the game models name but their skeletons lack, such as `spine_0` in the hostage. |
| `--anim-retarget-all <pak01_dir.vpk> --model-out <report>` | Every clip is retargeted onto another clip of its own skeleton. Every frame must decode to the source's rotations within one quantization step and to its translations, and the clip must save and reload with the source's frame count: 2,841 of 2,841 (239,593 frames, worst rotation gap 0.12 millionths). Clips are also retargeted across skeletons that share at least 8 bones by name, with every matched bone carrying the source rotation. Only 2 skeleton pairs in the game qualify; most skeletons belong to weapons with their own bone names. For each of the 4 skeletons that clips use as their main skeleton, a new 30-frame clip is built from the reference pose: it must decode to the reference, take keys, and save and reload with 30 frames (4 of 4). |
| `--model-gltf-all <pak01_dir.vpk> --model-out <report>` | Every model with a mesh is exported as `.glb` and read back by Plumb's reader. Positions and UVs must be bit-identical, every LOD 0 triangle must keep its indices, joints must carry their bone names, and each vertex's strongest skin weight must survive. Then positions moved by 2 units are imported back, the model is saved, reloaded and checked vertex by vertex, and the import undoes exactly: 13,992 of 13,992 (25.3 million vertices, 26.9 million triangles, 5.1 million skinned vertices). |
| `--model-joints-all <pak01_dir.vpk> --model-out <report>` | In every model with joints, the first joint's limits are set and read back, a joint is added (both frames must agree on its anchor) and removed, and the model reloads identically and undoes exactly. Each model then runs 3 seconds as a ragdoll, which must stay finite, above the ground and within 5% of every joint length: 83 of 83 pass (1,134 joints, all bones found, 1,124 with both frames on one anchor, worst stretch under 0.01%). |
| `--model-hull-all <pak01_dir.vpk> --model-out <report>` | Every hull in the game is rebuilt from its vertices and compared: 1,236 of 1,236 models pass. Of 7,997 hulls, 527 are stored empty. All 7,470 others build, every stored vertex ends up on the rebuilt hull, bounds, centroid and maximum radius match everywhere, and the volume matches Valve's stored value in all 7,470. 7,377 are written back exactly as valid half-edge meshes with the same volume and reload identically. The other 93 need more than the format's 255 half-edges, so no exact write exists; the support-point fallback writes them, and the gate fails if any hull cannot be written. No hull has unpaired, same-direction or three-way edges. |
| `--model-weights-all <pak01_dir.vpk> --model-out <report>` | All vertices of the first mesh of every skinned model go through normalize, add, subtract, set, smooth, mirror, auto and transfer. After each edit the model is saved and reloaded, every vertex must carry exactly the computed weights summing to one, vertices without weight data and every unselected vertex must be unchanged, and transferring from the same mesh must change nothing. Then the model saves identically and all eight edits undo exactly: 759 of 759 (15.6 million vertex checks, 166,521 vertices changed by mirroring). |
| `--model-skin-all <pak01_dir.vpk> --model-out <report>` | In every skinned model, 16 vertices are bound to the last bone. After a reload exactly those vertices weigh fully on it, every other vertex keeps its bones and weights, positions are unchanged, and the bind undoes exactly: 377 of 377. |
| `--model-physics-all <pak01_dir.vpk> --model-out <report>` | In every model whose first physics part has hulls, spheres or capsules, the part is scaled 1.5x and moved. Every hull coordinate is checked, every hull must still lie inside its own planes, the model must reload identically, and undo must restore it: 1,371 of 1,371 (7,467 hulls, 274,932 coordinates). |
| `--anim-import-all <pak01_dir.vpk> --model-out <report>` | Every clip is exported as an SMD animation, read back by Plumb's reader, imported onto itself by bone name and encoded. Every sampled frame must match the source within one quantization step, and every 10th clip is also saved and reloaded: 2,841 of 2,841 (72,923 frames, worst rotation gap 0.12 millionths, 1.27 GB of SMD text). Every clip is also written as a `.glb` animation, read back, resampled at its frame rate and imported by node name to the same tolerance: 2,841 of 2,841 (worst rotation gap 0.18 millionths, 871 MB of glb). The same goes through `.dmx`, binary 5 for most clips and keyvalues2 for every 10th: 2,841 of 2,841 (284 as text, worst rotation gap 0.18 millionths, 663 MB binary and 243 MB text). Binary DMX stores times in ten-thousandths of a second, so a key within 60 µs of a sample time counts as on it. |
| `--model-uv-all <pak01_dir.vpk> --model-out <report>` | Every model's first draw call is unwrapped. Every UV must land in the unit square, the triangle count must stay and the vertex count must grow by exactly the seam vertices, and the model must reload identically and undo exactly: 13,943 of 13,943 (17.5 million triangles, 2.4 million charts, 3.6 million seam vertices, 47% of the square used on average). 48 calls with morph targets and 1 without texture coordinates are skipped. |
| `--graph-edit-all <pak01_dir.vpk> --model-out <report>` | In every graph, the first number field of every node that has one is raised by 0.5, and the first two clip resources are swapped. Each graph is saved, reloaded identically, decoded again with every change in place, and must still reach a clip: 232 of 232 (15,555 node fields, 187 clip swaps). |
| `--graph-all <pak01_dir.vpk> --model-out <report>` | All 232 graphs (42,936 nodes) load with every node link and data slot in range. All 232 reach a clip with default parameters; in 192 that clip is in the archive (the rest are templates whose clips come from variations). Driving each graph's ID parameters through every ID it or its referenced graphs compare, once with its bool parameters off and once on, reaches 694 distinct clip paths. 222 of the 225 referenced graph slots load and evaluate; the other 3 are in the base viewmodel templates, whose slots are only filled by a weapon's variation. |
| `--anim-roundtrip <pak01_dir.vpk> --model-out <report>` | All 2,841 `.vnmclip_c` decode; all 391,198 frames sample with 0 invalid rotations out of 10.4 million and no reads outside the data; track counts match all 70 skeletons; all clips, skeletons and 232 graphs save and reload identically. Every frame is also encoded again with Plumb's encoder. 2,452 clips come back byte-identical; in the rest the encoder sometimes picks a different but equivalent component (0.04% of 38.5 million values). Every re-encoded pose decodes to the original within one quantization step (0 mismatches). |
| `--model-interchange-all <pak01_dir.vpk> --model-out <report>` | Every model with a mesh is written as `.obj` and `.smd` and read back by Plumb's readers. The `.obj` must keep every vertex, UV and LOD 0 face. The `.smd` must keep every LOD 0 triangle, bone name and parent, and skin weight, and its bind skeleton must put every bone where the model has it, including bones at gimbal lock. Every 10th model is also lifted 3 units in the `.smd`, imported, saved, reloaded and checked: 13,992 of 13,992 both ways (25.3 million vertices, 26.9 million triangles, 1,399 imports). |
| `--model-decimate-all <pak01_dir.vpk> --model-out <report>` | Every model with a mesh is decimated to half its triangles. Each must lose triangles, keep exactly the same open edges, reload identically, draw the right number of triangles, shrink its index buffers by exactly the triangles taken out, carry recomputed normals that match the new surface (85.5 million checked), and undo exactly: 10,138 of 10,138 (26.0 million triangles to 16.1 million, mean error 0.41 units). 9.37 million of the 9.91 million removed triangles leave the index buffers; the rest are in meshlet or morph draw calls. The other 3,854 have nothing collapsible because every vertex sits on a seam or open edge. The worst error, 1,018 units, is on the dust skydome, which is a sky sphere thousands of units across. |
| `--model-geometry-all <pak01_dir.vpk> --model-out <report>` | In every model with an editable mesh, a triangle that is the only face on its three vertices is extruded 2 units, inset, bevelled, split, welded, mirrored, bridged to a distant triangle, flipped and given recomputed normals. After each operation the model must reload with exactly the vertex and index counts the operation makes. Extruded vertices must sit 2 units along the face normal, and the extruded model must reload identically. Written normals must match the surface and tangents must be perpendicular to them. Every operation must undo to the original bytes: 13,977 of 13,977 (17.3 million vertices added, 17.9 million triangles changed, 55,904 written normals checked; 13,661 bridges, the rest have no suitable second triangle). 202 welds are refused because they would empty a two-triangle draw call. 24 models have no mesh the operations can take (one has morph targets). A second pass extrudes a face in the last vertex buffer of each of the 48 morph meshes: 47 grow within the morph grid with the morph block unchanged, reload identically and undo exactly, and one is refused because its grid has no room. |
| `--model-normals-all <pak01_dir.vpk> --model-out <report>` | Every stored normal in the game is decoded and compared with smooth normals built from the triangles: 14.65 million packed 32-bit normals (mean dot product 0.90), 10.21 million 8-bit compressed ones (0.89) and 0.45 million floats (0.88). Every one encodes back to the same normal and tangent, and every decoded tangent is perpendicular to its normal. 11,190 stored 8-bit values outside the format's range are counted apart. Of the game's 18,821 draw calls, none uses meshlets and 223 are on morphing meshes. |
| `--model-brush-all <pak01_dir.vpk> --model-out <report>` | In every model skinned to more than one bone, the weight brush paints the last bone onto a fifth of the model and then removes some of it again. Only vertices inside the brush change, the bone's weight moves the right way, weights sum to one, the model reloads with the painted weights, and the strokes undo to the original bytes: 200 of 200 (137,006 vertices painted). 382 skinned models use a single bone and 177 have no weight field. |
| `--model-import-all <pak01_dir.vpk> --model-out <report>` | A UV sphere written as `.obj` text is imported into the first plain draw call of every model. The call must draw exactly the sphere's triangles, and positions, UVs and normals must come back. The model must reload identically and undo to its original bytes: 13,991 of 13,991. Every skinned model also takes the sphere as `.smd`, weighted half to its root bone and half to a new bone, which must be added once. Every vertex must reload on those two bones with those weights: 758 of 758. Models whose buffers have no weight field keep each vertex on its strongest bone (1.35 million vertices imported). |
| `--model-physmesh-all <pak01_dir.vpk> --model-out <report>` | Every physics mesh in the game is read and its tree checked (4,918 of 4,918), rebuilt by Plumb's builder and checked again (4,918 of 4,918, 952,296 nodes against Valve's 962,130), and written back. The first mesh part of each model is then moved 1, −2, 3 and scaled 1.25: every vertex must land exactly and the tree must still check (4,605 parts). All 4,611 models reload identically. |
| `--model-dmx-all <pak01_dir.vpk> --model-out <report>` | Every model with a mesh is written as keyvalues2 DMX and as binary DMX version 5, read back and turned into an import. Every vertex position, UV, LOD 0 triangle, joint name, joint parent and skin weight must come back (exactly from binary, within text rounding from keyvalues2): 13,992 of 13,992 (25.3 million vertices, 26.9 million triangles, 4.55 GB of text, 1.72 GB of binary). |
| `--anim-curves-all <pak01_dir.vpk> --model-out <report>` | In every clip with three or more frames, a middle bone's X curve is raised 20 degrees at the middle frame through the curve editor's key. The clip is baked, and the bone must reach exactly those angles: 2,419 of 2,419, worst gap 0.18 millionths. |
| `--anim-blend-all <pak01_dir.vpk> --model-out <report>` | Every multi-frame clip is paired with the previous clip of its skeleton and blended four ways: override at weight 0, which must give the first clip; override at weight 1, which must give the second, resampled; additive at weight 0, which must give the first; and override through the subtree mask of a middle bone, which must give the second clip inside the subtree and the first outside it. Each blend is baked, saved and reloaded before it is checked: 2,755 of 2,755 pairs (229,432 frames, worst rotation gap 0.18 millionths). |
| `--anim-events-all <pak01_dir.vpk> --model-out <report>` | Every clip's root motion and events are read. For the 127 clips whose root moves, the computed total delta matches Valve's in 126 and the linear velocity in all 127. The root motion is doubled, saved and reloaded with doubled translations, doubled linear velocity and the same angular velocity: 127 of 127. In the 1,083 clips with events (4,605 events in 7 classes), the first event is moved, an ID event is added and the last removed, and the clip saves and reloads with exactly those changes: 1,083 of 1,083. |
| `--model-aim-all <pak01_dir.vpk> --model-out <report>` | In every model with a bone at least four deep, the deepest bone aims over a three-bone chain at a target off to the side, from a point 4 units along its axis. It must end within half a degree with every bone length kept: 140 of 140, worst 0.0000 degrees. |
| `--model-presets-all <pak01_dir.vpk> --model-out <report>` | Every model's hitboxes are saved as a preset, the preset is changed and applied, every hitbox is checked against it, and the model reloads identically and undoes exactly: 339 of 339 (7,061 hitboxes). |
| `--model-rig-presets-all <pak01_dir.vpk> --model-out <report>` | Every model's attachments and joint limits are saved as a rig preset, read back, changed and applied, checked, and the model reloads identically and undoes exactly: 630 of 630 (2,324 attachments, 1,134 joints). |
| `--model-companion-all <pak01_dir.vpk> --model-out <report>` | Every glove is merged onto the first-person arms by bone name: 11 of 11, all skin weight on shared bones, worst bind gap 0.0001 units. Every weapon model sits on the `wpn` bone: 81 of 81. Every agent variant shares its base agent's skeleton: 18 of 18. |
| `--model-checks-all <pak01_dir.vpk> --model-out <report>` | All 6 templates find and load their game model. Every model is checked. 13,783 of 14,001 have no problems. The game itself names 404 bones its skeletons lack, uses 149 materials that are not in `pak01`, and has 9 models with no readable mesh. A bone name planted in each of the 768 skinned models is reported every time. |
| `--weapons-test <pak01_dir.vpk> --weapons-out <report>` | 71 weapon models and 1,456 skins load. |
| `--self-test <report>` | Undo exactness, typed and summed input, minus signs that type back, bone matrix inversion, capsule fitting, clip rotation decoding, clip track reads, IK, both meshopt encoders in both versions, bone transform and matrix round trips, MurmurHash2, A/B swaps with their own undo histories, autosave staying off in headless runs, and the edited model handed to other tools only at its own game path. The path tracer's tree is checked against a brute-force search on 600 rays, two renders with one seed must match byte for byte, a grey plane under a unit light must reflect albedo over pi, and the floor behind a box must lie in its shadow. A one-capsule body must mesh onto its surface within 0.02 units, face outward and weigh fully on its bone, and painted spheres, mirrored copies and bands must land in the right texels. |

## Not done yet

These are on the plan in `plumb-model-editor-plan.md` and are not in the editor yet:

- importing animations;
- angle-based unwrapping and hand-moving UVs in the UV pane; dropping vertices that decimation leaves unused;
- adding and removing graph nodes and transitions;
- matching the game's exact orthographic coverage for physics meshes; writing the 93 hulls whose true hull needs more than 255 half-edges exactly (the format cannot hold them; they are written as support-point approximations); one morph mesh whose grid is full.