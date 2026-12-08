#include "plugins/models/tools/mcp/mcp.h"
#include "plugins/models/tools/studio/studio.h"
#include "plugins/models/tools/body/body.h"
#include "plugins/models/tools/save/save.h"
#include "plugins/models/tools/graph_edit/graph_edit.h"
#include "plugins/models/tools/hitbox/hitbox.h"
#include "plugins/models/tools/mesh/mesh.h"
#include "plugins/models/tools/weights/weights.h"
#include "plugins/models/views/inspector/inspector.h"
#include "plugins/shared/disk/disk.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "assets/kv3_text/kv3_text.h"

const plugin::mcp_tool_info models::model_mcp_tools [ model_mcp_count ] = {
	{ "model_archive", "Open a Source 2 game archive (for Counter-Strike 2: game\\csgo\\pak01_dir.vpk) so models and their materials can be read from it. Game files are never changed.", "path!:Full path to the archive" },
	{ "model_list", "List the models (.vmdl) in the open archive. Filter matches part of the path.", "filter:Part of the path|limit#:Most results, default 100" },
	{ "model_open", "Open a model to edit: a game path from the open archive like weapons/models/ak47/weapon_rif_ak47.vmdl, or a .vmdl_c file on disk.", "path!:Game path or file path" },
	{ "model_outline", "The model's outline: numbered rows for meshes, materials, body groups, LODs, bones, attachments, hitbox sets, hitboxes, physics parts, animations and sequences. Row numbers are what the other tools take.", "kind:Only this kind: mesh, material, body, lod, bone, attachment, hitboxset, hitbox, physics, animation or sequence|filter:Part of the name" },
	{ "model_fields", "Every field under an outline row as dotted paths with values, such as m_vMinBounds.0 = -2.5.", "row#!:Row number from model_outline" },
	{ "model_set", "Set a field under an outline row. The first part of the path is searched for under the row, later parts are child keys or array positions, like m_vMinBounds.2 or m_flShapeRadius. Numbers take a number or a sum, flags take true or false.", "row#!:Row number from model_outline|field!:Field path|value!:New value" },
	{ "model_stats", "Counts for the open model: vertices, triangles, draw parts, bones, LODs, mesh groups, material groups and resource blocks.", "" },
	{ "model_bones", "The skeleton: every bone with its index, parent and bind position, its position in model units (x forward, y left, z up) and its own X, Y and Z axes in model space, the axes model_key rotates about.", "filter:Part of the bone name" },
	{ "model_undo", "Undo the last edit.", "" },
	{ "model_redo", "Redo the last undone edit.", "" },
	{ "model_history", "The edit history, with the current step marked.", "" },
	{ "model_save", "Write the model as .vmdl_c into a folder, keeping its game path under it, then reload and compare every block.", "folder!:Folder to write into" },
	{ "model_verify", "Reopen what model_save wrote and compare every block with the edited model.", "folder!:The folder given to model_save" },
	{ "model_fit_hitbox", "Fit a hitbox to the vertices weighted to its bone: boxes take the bounds, capsules run along the longest side with the radius of the widest cross side. One undo step.", "row#!:Hitbox row from model_outline" },
	{ "model_animations", "The model's animation clips with frame count, frames per second and whether they loop.", "filter:Part of the clip name" },
	{ "model_pose", "Play a clip in the viewport, paused at a frame, and return every bone's animated world position at that frame. Sampling is deterministic. An empty clip returns to the bind pose.", "clip:Clip name from model_animations|frame#:Frame number, default 0|filter:Only bones whose name contains this" },
	{ "model_game_clips", "Find Counter-Strike 2 animation clips (.vnmclip) whose skeleton shares bones with the open model, so they can be played on it. Filter narrows by path, like viewmodel/rifle/rifle_ak or chicken.", "filter!:Part of the clip path|limit#:Most results, default 40" },
	{ "model_game_clip", "Play a game animation clip on the open model, mapping its tracks to the model's bones by name, paused at a frame, and return the animated bone positions. Works for viewmodel weapon clips on weapon models (their secondary weapon track) and for character clips on matching skeletons.", "path!:Clip path like animation/anims/viewmodel/rifle/rifle_ak/draw_ak.vnmclip|frame#:Frame number, default 0|filter:Only bones whose name contains this" },
	{ "model_transform_mesh", "Move and scale one of the model's meshes. The vertex buffers are rewritten, meshopt-compressed again if they were, and the edit is one undo step. Offsets are in Source units (Z up); scale is about the mesh's bounds center.", "mesh#!:Mesh number, 0 for the first mesh in the outline|x:Offset along X|y:Offset along Y|z:Offset along Z, up|scale:Uniform scale, default 1" },
	{ "model_effect", "Play a particle effect in the Model Editor viewport with control point 0 held on an attachment, such as a muzzle flash on muzzle_flash. The effect follows the attachment and loops. An empty path stops it.", "row#!:Attachment row from model_outline|path:Game path like particles/weapons/cs_weapon_fx/weapon_muzzle_flash_assaultrifle.vpcf, or a .vpcf_c file; empty stops" },
	{ "model_select", "Select vertices: rule mesh (all vertices of mesh number value), above or below (vertices higher or lower than value in Source Z), grow (add vertices sharing a triangle with the selection) or clear. Returns the count.", "rule!:mesh, above, below, grow or clear|value:Mesh number or height|add:true to add to the selection" },
	{ "model_move_selection", "Move the selected vertices by x y z in Source units and scale them about their center, as one undo step.", "x:Offset along X|y:Offset along Y|z:Offset along Z, up|scale:Uniform scale, default 1" },
	{ "model_delete_faces", "Delete the faces whose three corners are all selected, as one undo step. The triangles are collapsed in the index buffer, so draw ranges stay valid.", "" },
	{ "model_bind_vertices", "Bind the selected vertices fully to one bone (weight 1), rewriting their blend indices and weights. The bone is added to the mesh's bone remapping table when it is not there yet. One undo step.", "bone!:Bone name from model_bones" },
	{ "model_bone_weights", "Skin influence per bone: how many vertices each bone moves and their summed weight, largest first. Bones that move no vertex are left out.", "limit#:Most bones listed, default 40" },
	{ "model_ik", "Pose the skeleton with IK and show it on the skinned mesh: two_bone moves the bone's parent and grandparent so the bone reaches the target (like a hand or foot); look_at turns the bone so its forward axis points at the target (like a head); aim turns a chain of bones ending at the bone, sharing the rotation along the chain, until the bone's forward axis from an attachment (like a muzzle) points at the target. Starts from the current pose and returns where the bone ended up, or for aim how many degrees off it is.", "bone!:Bone name|x!:Target X in Source units|y!:Target Y|z!:Target Z, up|mode:two_bone, look_at or aim, default two_bone|chain#:Bones in the aim chain, default 3|attachment:Attachment to aim from, default the bone origin" },
	{ "model_graph", "Open a Counter-Strike 2 animation graph (.vnmgraph) for the open model, evaluate it with default parameters and play the clip it reaches. Returns the control parameters, the active node chain from the root to the clip, and the clip.", "path!:Graph path like animation/graphs/chicken/chicken.vnmgraph" },
	{ "model_graph_set", "Set a control parameter of the open graph (IDs as text, bools as true or false, floats as numbers), evaluate the graph again and play the clip it now reaches.", "parameter!:Parameter name from model_graph|value!:New value" },
	{ "model_clip_rotate", "Edit the playing game clip: rotate one bone by an angle about an axis in its parent space on every frame. Animated tracks are re-encoded frame by frame, still tracks get a new constant rotation. The model shows the edited clip at once.", "bone!:Bone name|x!:Axis X|y!:Axis Y|z!:Axis Z|degrees!:Angle" },
	{ "model_clip_save", "Save the playing game clip, with its edits, as .vnmclip_c under a folder at its game path, then reload it and compare every frame.", "folder!:Folder to write into" },
	{ "model_transform_physics", "Move and scale a physics part: convex hull vertices, hull planes, bounds, centroid and radii, spheres and capsules. Scale is about the part's center. One undo step.", "row#!:Physics row from model_outline|x:Offset along X|y:Offset along Y|z:Offset along Z, up|scale:Uniform scale, default 1" },
	{ "model_buffers", "List every vertex and index buffer of the open model: element count, stride, whether it is meshopt-compressed, stored size and the size Plumb's own meshopt encoder writes. Every compressed buffer is re-encoded and decoded back to prove it saves exactly.", "" },
	{ "model_rename_bone", "Rename a bone everywhere it is named: the model skeleton, mesh skeletons, hitboxes, attachments, physics bodies (with their name hashes) and embedded animation channels. One undo step.", "bone!:Current bone name|name!:New name, not used by another bone" },
	{ "model_add_bone", "Add a bone under a parent with a local offset (and optional rotation in degrees), at the end of the skeleton. One undo step.", "name!:New bone name|parent:Parent bone name, empty for a root bone|x:Local offset X in Source units|y:Local offset Y|z:Local offset Z|rx:Rotation about X in degrees|ry:Rotation about Y|rz:Rotation about Z" },
	{ "model_reparent_bone", "Move a bone under another parent and keep its world pose. The new parent must come earlier in the skeleton and must not be below the bone. Mesh skeletons get the new parent name. One undo step.", "bone!:Bone name|parent:New parent name, empty for the root" },
	{ "model_remove_bone", "Remove a bone that nothing is skinned, attached or hit-tested to. Its children move to its parent and keep their world pose; later bone indices shift. Explains what blocks the removal otherwise.", "bone!:Bone name" },
	{ "model_bind_pose", "Set a bone's bind pose (local offset, and rotation in degrees when given). The inverse bind matrices of the bone and everything below it are updated so the mesh stays where it is at rest. One undo step.", "bone!:Bone name|x!:Local X|y!:Local Y|z!:Local Z|rx:Rotation about X in degrees|ry:Rotation about Y|rz:Rotation about Z" },
	{ "model_attachment", "Add an attachment on a bone at a local offset, or move an existing attachment to a new offset. One undo step.", "name!:Attachment name|bone:Bone for a new attachment|x:Offset X in Source units|y:Offset Y|z:Offset Z" },
	{ "model_weights", "Edit the skin weights of the selected vertices (select with model_select first): add, subtract or set a bone's weight by amount, smooth with triangle neighbors, normalize, mirror from the other side (left/right bones swapped by name), auto-weight from the distance to each deforming bone, or transfer from the nearest vertex of another mesh. Every vertex keeps at most 4 bones summing to exactly 1. One undo step.", "op!:add, subtract, set, smooth, normalize, mirror, auto or transfer|bone:Bone name for add, subtract and set|amount:Weight for add, subtract and set, default 0.25|mesh#:Source mesh number for transfer, default 0" },
	{ "model_hull", "Rebuild convex physics hulls with Plumb's own quickhull: rebuild every hull of a physics part from its own vertices (after editing them), or replace the part's first hull with the convex hull of the selected mesh vertices. Writes half-edges, planes, volume, area, centroid, bounds and radii. One undo step.", "row#!:Physics row from model_outline|from:part (rebuild its hulls) or selection (hull from selected vertices), default part" },
	{ "model_joints", "List the physics joints: type, the two bodies' bones, swing and twist limits in degrees, the anchor, and how closely the two joint frames agree on it.", "" },
	{ "model_joint", "Edit physics joints: limits sets swing max and twist min/max (degrees) and enables both; add joins two bodies, anchored at the second body's bone; remove deletes a joint. One undo step.", "op!:limits, add or remove|index#:Joint number for limits and remove|body1#:First body for add|body2#:Second body for add|swing:Swing limit in degrees|twist_min:Twist minimum in degrees|twist_max:Twist maximum in degrees" },
	{ "model_ragdoll", "Preview the model as a ragdoll: its physics joints become a chain of bodies that falls under gravity onto the ground below the model, with joint lengths and swing limits held, then the skinned mesh is posed by the result. Deterministic for a given time.", "seconds:Simulated time, default 2" },
	{ "model_export_gltf", "Export the open model, with its edits, as a glTF 2.0 binary (.glb): LOD 0 meshes with normals and UVs, materials by name, the skeleton as a skin, and every embedded animation. Opens in Blender and other tools.", "path!:Full path of the .glb to write" },
	{ "model_import_gltf", "Import a .glb back into the open model: vertex positions from the file replace the model's, so a model exported with model_export_gltf, reshaped in another tool and exported again comes back with its edits. One undo step.", "path!:Full path of the .glb to read" },
	{ "model_key", "Set a rotation key on a bone of the playing game clip at a frame (degrees about X, Y, Z, applied on top of the clip's own rotation). Keys are interpolated with slerp between frames and held before the first and after the last; the clip is encoded again at once and can be saved with model_clip_save. Use op clear to remove a bone's keys (or all keys with no bone).", "bone:Bone name|frame#:Frame number|rx:Rotation about X in degrees|ry:Rotation about Y|rz:Rotation about Z|tx:Translation along X in the parent's space|ty:Translation along Y|tz:Translation along Z|op:set or clear, default set" },
	{ "model_keys", "List the keyed bones of the playing game clip and their key frames.", "" },
	{ "model_retarget", "Retarget the playing game clip (with its keys) onto another skeleton and bake it as a new .vnmclip_c: bones are matched by name, rotations are copied, translations are scaled by the two skeletons' reference bone lengths, and unmatched bones keep the target's reference pose. A clip of the target skeleton serves as the template. The result is written under the folder as <template folder>/<source>_retargeted.vnmclip_c and can be played with model_game_clip.", "template!:A clip of the target skeleton, game path or file|folder!:Folder to write into" },
	{ "model_new_clip", "Start a new clip from scratch for the model's skeleton: every bone in the reference pose for the given frame count, using the playing game clip as the template. Key it with model_key and save it with model_clip_save.", "frames#!:Number of frames|fps:Frames per second, default 30" },
	{ "model_camera", "Switch the viewport between the orbit camera and the viewmodel camera, which looks along +X from an eye point behind, beside and above the model origin like the first-person view, with a horizontal field of view in degrees (CS2 uses 68 for 16:9). Turning it off returns to the previous orbit view.", "mode!:viewmodel or orbit|fov:Horizontal field of view in degrees, default 68|x:Eye X relative to the model origin in Source units, default -18 (behind)|y:Eye Y, default -5|z:Eye Z, default 3.5 (up)" },
	{ "model_turntable", "Export a turntable of the open model: the camera turns once around it in the given number of frames at 640x360, written as numbered PNG files into a folder or as an H.264 .mp4 (Plumb's own writer). Runs over the next frames of the app; the status line reports when it is done.", "path!:Folder for PNG frames, or a path ending in .mp4|frames#:Frame count, default 72" },
	{ "model_fork", "Fork the open model to a new game path: later saves write it there (for example models/mine/crate_red.vmdl), so a game model can be the start of a new one without touching the original.", "path!:New game path ending in .vmdl" },
	{ "model_export_vmdl", "Write the open model as ModelDoc-style .vmdl source (KV3 text) under a folder at its game path: render mesh, material group, attachments with parent bones and offsets, hitbox sets with boxes and capsules, body groups and animations, with the mesh and animations exported beside it as .glb.", "folder!:Folder to write into" },
	{ "model_save_vpk", "Save the open model, and the edited game clip if there is one, into a .vpk at their game paths, so the package mounts like game content. The VPK is opened again with Plumb's reader before reporting.", "path!:Path of the .vpk to write" },
	{ "model_diff", "Compare the open model with the file as it was opened: every changed, added or removed field in each structured block by its path with old and new values, and every raw block (mesh buffers) whose bytes changed.", "" },
	{ "model_checks", "Check the open model for problems: names of bones the skeleton does not have, skin weights that do not sum to one, hitboxes with no size, materials missing from the archive, joints on bodies that do not exist, and missing meshes.", "" },
	{ "model_autosave", "Write the open model now as an autosave (.vmdl_c plus a .txt beside it holding the game path), or restore one. The editor also autosaves to the settings folder a minute after the last edit; with no path these use that file.", "op!:save or restore|path:File to write or read, default the settings-folder autosave" },
	{ "model_ab", "A/B compare: mark copies the current model and its undo history as B, swap trades the shown model with B (each keeps its own undo history), clear forgets B.", "op!:mark, swap or clear" },
	{ "model_export_file", "Export the open model by file type: .glb (glTF with skeleton and animations), .obj (Y-up, every vertex in order, LOD 0 faces grouped by part with usemtl) .smd (Valve SMD in Source Z-up axes with nodes, the bind skeleton and weighted triangles) or .dmx (keyvalues2 DmeModel with joints, vertex data, weights and face sets).", "path!:Path ending in .glb, .obj, .smd or .dmx" },
	{ "model_import_file", "Import vertex positions from a .glb, .obj or .smd edited in another tool into the open model as one undoable step. The file must have the model's vertices (.glb, .obj) or LOD 0 triangles (.smd) in the exported order; positions within rounding of the current ones are kept exactly.", "path!:Path ending in .glb, .obj or .smd" },
	{ "model_new", "Start a new model from a template: the matching game model is opened and forked to the new game path, so edits and saves never touch the game file. Templates: prop (static prop with hull and LODs), character (skinned agent with hitboxes, joints, body groups), weapon (world rifle), knife, chicken (small animated creature), hostage (civilian character).", "template!:prop, character, weapon, knife, chicken or hostage|path:New game path ending in .vmdl" },
	{ "model_preset", "Hitbox presets: save writes every hitbox of the open model (bone, box bounds, capsule radius) to a text file; apply sets the hitboxes of the open model on the same bones (case-insensitive, in order) from such a file as one undoable step, for example to carry tuned hitboxes from one agent to its variants.", "op!:save or apply|path!:Preset file" },
	{ "model_decimate", "Reduce triangles for a lighter LOD with Plumb's own quadric decimation: vertices are collapsed into neighbours by least quadric error, open edges and UV seams stay locked so no holes open, collapses that would flip a face are refused, and removed triangles become degenerate so draw ranges stay valid. One undoable step; reports triangles before and after and the max and mean error in units.", "keep#!:Share of triangles to keep, between 0 and 1|mesh#:Mesh number, default every mesh" },
	{ "model_view", "Set the viewport render mode: lit, albedo, normals, uv, clay or wireframe (wireframe shows the result of model_decimate).", "mode!:lit, albedo, normals, uv, clay or wireframe" },
	{ "model_geometry", "Change mesh topology on the selected vertices as one undo step: extrude (faces outward by amount units, with side walls), inset (border pulled in by fraction amount), bevel (inset by amount, then out by depth), split (detach faces), weld (merge vertices within amount units), mirror (copy whole draw calls across axis amount: 0 x, 1 y, 2 z), bridge (join two face groups with a tube), flip (reverse winding) or normals (recompute smooth normals and tangents of the selected vertices in the game's own compressed format). Faces count as selected when all three corners are. New vertices get recomputed normals and become the selection.", "op!:extrude, inset, bevel, split, weld, mirror, bridge, flip or normals|amount#:Distance, fraction or axis|depth#:Bevel depth" },
	{ "model_brush", "One weight brush dab as one undo step: adds strength times a smooth falloff, (1 - (d/r)^2)^2, of the bone's weight to every vertex within radius units of a vertex, or removes it with subtract. Weights stay at four bones summing to one.", "bone!:Bone name|vertex#!:Center vertex number|radius#:Brush radius in units|strength#:Weight added at the center|subtract?:Remove weight instead" },
	{ "model_import_mesh", "Import new geometry from a .glb, .obj, .smd or .dmx (keyvalues2 text or binary) into a draw call of the open model as one undo step: the file's vertices are appended to the vertex buffer (copying the layout of the call's first vertex), its triangles replace the call's, and positions, UVs, normals (or recomputed ones) and skin weights are written in the game's own formats. Bones are matched by name; with skeleton true, bones the model lacks are added at the file's bind positions under their parents.", "path!:.glb, .obj, .smd or .dmx file|mesh#:Mesh number, default 0|call#:Draw call number in that mesh, default 0|skeleton?:Add the file's missing bones, default true" },
	{ "model_physics_mesh", "Edit a physics part's triangle mesh as one undo step: rebuild builds its bounding-volume tree again with Plumb's own builder (median splits on the longest axis, four triangles per leaf) and recomputes the bounds; selection replaces the mesh with the selected render faces in the part bone's space first and estimates its orthographic coverage on a 9x9 grid.", "row#!:Physics row from model_outline|from:rebuild or selection, default rebuild" },
	{ "model_root_motion", "Report or edit the root motion of the playing game clip: scale multiplies every frame's root translation per axis, offset adds a straight-line drift that grows to the given amount by the last frame, flatten drops the vertical motion. The total delta and linear velocity are recomputed; Valve's stored angular velocity is kept, scaled by how much the turning changed. Save with model_clip_save.", "op:report, scale, offset or flatten, default report|x#:X factor or offset|y#:Y factor or offset|z#:Z factor or offset" },
	{ "model_events", "List or edit the events of the playing game clip (sound, particle, ID, orientation warp, material attribute, legacy, float curve). Times are fractions of the clip from 0 to 1. add makes an ID event, move sets an event's start and duration, remove deletes one. Save with model_clip_save.", "op:list, add, move or remove, default list|index#:Event number for move and remove|id:ID for add|start#:Start as a fraction of the clip|duration#:Duration as a fraction of the clip" },
	{ "model_blend_clip", "Blend another clip of the same skeleton into the playing game clip and bake the result as <clip>_blend.vnmclip_c under a folder: override slerps every bone toward the other clip by the weight; additive adds the other clip's motion relative to its first frame on top (layering a recoil or breathing on a walk). A mask bone limits the blend to that bone and everything under it, like an upper-body layer. The other clip is resampled to this clip's length.", "path!:The clip to blend in, game path or file|weight#:Weight from 0 to 1, default 0.5|mode:override or additive, default override|mask:Bone whose subtree is blended, default every bone|folder!:Folder to write into" },
	{ "model_onion", "Onion skin for the playing clip: draws ghost skeletons of the poses count frames-steps before and after the current frame (wrapping for looping clips). Step 0 turns it off.", "step#!:Frames between ghost poses, 0 to turn off|count#:Ghost poses each way, 1 to 4, default 2" },
	{ "model_companion", "Show other models with the open one, for display only: add loads a model from the archive or disk and either follows the open model's bones by name (gloves on arms, a variant's parts on its agent) or, with attach, rides rigidly on one bone (a weapon on the arms' wpn bone). Companions are skinned by the open model's animation and pose. list and clear manage them; at most four.", "op!:add, list or clear|path:Model path for add|attach:Bone to ride on instead of following bones by name" },
	{ "model_viewmodel", "First-person preview: with a weapon model path, opens the first-person arms, puts the weapon on the wpn bone and a glove on the hands. With fire, reload, draw, inspect or idle, plays that clip of the weapon's viewmodel graph on the arms; fire also plays a muzzle flash (or the given effect) on the weapon's muzzle attachment.", "action!:A weapon model path, or fire, reload, draw, inspect or idle|extra:Glove model path for setup, or an effect path for fire" },
	{ "model_curve", "Curve editor for a bone of the playing game clip: report lists its rotation curves (x, y, z in degrees, Euler ZYX) by frame; set keys one channel to a value at a frame, keeping the other two, which bakes the clip like model_key; show opens the curve pane in the viewport and off closes it.", "bone!:Bone name|op:report, set, show or off, default report|frame#:Frame for set|channel#:0 x, 1 y, 2 z|degrees#:New value for set" },
	{ "model_graph_edit", "Edit the open animation graph and save it: fields lists a node's number, bool and string fields (one level into sub-objects, like m_transitionDuration.m_flValue); text prints the whole node as KV3 with its arrays, such as a state machine's states and transitions, or with no node the graph's parameters, referenced graph slots and resources; set changes one; resource replaces a clip the graph plays (index into m_resources) with another clip path; save writes .vnmgraph_c under a folder at its game path and checks it reloads identically. The graph pane updates at once.", "op!:fields, text, set, resource or save|node#:Node number for fields, text and set|field:Field key for set|value:New value for set, or clip path for resource|index#:Resource number for resource|folder:Folder for save" },
	{ "model_uv", "UV editor for one draw call: show opens a UV pane with the call's triangles in texture space; unwrap makes new UVs as one undoable step: faces are grouped into charts by their dominant axis, vertices shared by two charts are split so each chart has its own seam, every chart is projected along its axis at one shared scale and the charts are shelf-packed into the unit square with a margin. off closes the pane.", "op!:show, unwrap or off|mesh#:Mesh number, default 0|call#:Draw call in that mesh, default 0|margin#:Gap between charts as a share of the largest chart, default 0.02" },
	{ "model_render", "Render the open model offline with Plumb's own path tracer: a studio with a key, fill and rim area light and a seamless floor, game textures, soft shadows, a few bounces of indirect light, an edge-aware denoiser and filmic tone mapping. A .png path writes one still; a .mp4 path or a folder with frames above 1 writes a turntable (turn degrees over the frames) or, with animate, the playing clip frame by frame through Plumb's own H.264 writer. Finishes set roughness, metalness, sheen, tint, an optional PNG texture and an optional tangent-space normal map PNG per material whose path contains the match.", "path!:Output .png, .mp4 or folder|width#:Pixels, default 1920|height#:Pixels, default 1080|samples#:Samples per pixel, default 128|bounces#:Light bounces, default 4|frames#:Frame count, default 1|first#:First clip frame, default 0|step#:Clip frames per rendered frame, default 1|yaw#:Camera angle around the model in degrees, default 35|pitch#:Camera height angle in degrees, default 8|zoom#:Distance multiple, default 1|turn#:Degrees the camera turns over all frames, default 0|field#:Vertical field of view in degrees, default 30|exposure#:Exposure multiple, default 1|focus#:Height to aim at as a share of the model's height (0 feet, 1 top), default the middle|theme:dark or light studio, default dark|animate:true renders the playing clip|denoise:false skips the denoiser|finishes:match|roughness|metalness|sheen|rrggbb|texture.png|normal.png entries separated by ;" },
	{ "model_clip_file", "Move the playing game clip through SMD, glTF or DMX animation files, picked by the path's extension: export writes every frame of every bone in Source axes (.smd as local positions and Euler angles, .glb as a skeleton of nodes with one translation, rotation and scale channel per bone, .dmx as keyvalues2 with a DmeModel skeleton and a DmeChannelsClip of position and orientation logs); import reads an .smd, .glb or .dmx (keyvalues2 or binary) animation (from Blender or any DCC; glTF LINEAR, STEP and CUBICSPLINE channels and DMX logs are resampled at the clip's frame rate), matches its bones to the clip's skeleton by name, keeps the reference pose on unmatched bones, encodes it with the clip's compression layout and writes <clip>_import.vnmclip_c under a folder.", "op!:export or import|path!:.smd, .glb or .dmx file|folder:Folder for import" },
	{ "model_body", "Build a new body mesh around the open model's skeleton and import it into a draw call as one undo step, then unwrap its UVs. The description lists shapes on bones, offsets in model units (x forward, y left, z up) from the bone's bind position: auto [scale] fits a capsule to every bone from the current skin; capsule bone x y z bone x y z r0 r1; sphere bone x y z r; box bone x y z hx hy hz round [blend] [frame ux uy uz vx vy vz]; ellipsoid bone x y z rx ry rz [round] [blend] [frame ux uy uz vx vy vz] (frame turns the shape so its own x and y axes point along u and v); ring bone x y z major minor ax ay az stretch; a leading cut subtracts the shape; scale bone factor and drop bone adjust auto shapes; mirror copies later _l/_r shapes to the other side; cell, blend, falloff and smooth tune the mesh. Shapes blend smoothly, the surface is meshed with surface nets and projected onto it, and each vertex is weighted to the bones of its nearest shapes.", "spec!:Path to a .txt description, or lines separated by ;|mesh#:Mesh number, default 0|call#:Draw call, default 0|only:true empties every other draw call first|margin#:UV chart gap, default 0.02" },
	{ "model_paint", "Paint the texture of one draw call in 3D: every texel of the call's UV layout knows its point on the model, its normal and its bone, so operations work in model units (x forward, y left, z up) from bone bind positions. Lines: fill rrggbb [opacity]; bone rrggbb name... (name* matches a prefix, name+ includes children); sphere rrggbb bone x y z r [soft] [opacity]; box rrggbb bone x y z hx hy hz [soft]; capsule rrggbb bone x y z bone x y z r [soft]; band rrggbb x|y|z low high [soft]; plane rrggbb bone x y z nx ny nz [soft]; pattern stripes|diagonal|hex|dots|chevron|carbon|camo|noise rrggbb scale width [opacity]; grime rrggbb strength scale [rays] [reach]; occlusion strength [rays] [reach] bakes ray-traced ambient occlusion; mask <shape> | mask add|cut|and <shape> | mask invert | mask none limits later operations; mirror on|off repeats shapes on the other side; base [opacity] copies the material's own texture in; tint rrggbb [contrast] [opacity] recolours it and keeps its detail; relief raise depth | relief groove depth | relief noise scale depth | relief pattern kind scale width depth build a height map inside the mask, which becomes the canvas's normal map; size n sets the canvas; save path.png writes the image. The canvas shows in the viewport and in model_render.", "spec!:Path to a .txt description, or lines separated by ;|mesh#:Mesh number, default 0|call#:Draw call, default 0|size#:Canvas size in texels, default 2048|fresh:true starts a new canvas" },
	{ "model_subdivide", "Loop-subdivide one draw call as one undo step, one to three levels: every triangle becomes four, edge points take 3/8 of their two ends and 1/8 of the two opposite corners, and every vertex moves by Loop's rule toward its neighbours, so the surface smooths and gains detail to sculpt. Vertices are welded by position first, so UV seams stay closed; open and non-manifold edges stay creases and their corners stay put. New vertices interpolate UVs and skin weights from the edge they split, and their normals and tangents are recomputed in the game's compressed format.", "mesh#:Mesh number, default 0|call#:Draw call in that mesh, default 0|levels#:1 to 3, default 1" },
	{ "model_sculpt", "Sculpt one draw call as one undo step with a brush stroke: points are x y z centres in model units (Source axes, x forward, y left, z up), joined into dabs a quarter radius apart. Each dab moves the position-welded vertices within radius by a smooth (1 - (d/r)^2)^2 falloff, so UV seams never open: draw raises along the area normal, clay builds toward a raised plane, inflate pushes along each vertex normal, blob swells into a ball, smooth relaxes toward neighbours, flatten and scrape level to the area plane (scrape only cuts peaks), pinch pulls toward the stroke, crease cuts a pinched groove, grab moves by delta, and layer raises to a fixed height once per stroke. subtract inverts the direction; mirror repeats every dab across the x, y or z plane. Normals and tangents are recomputed in the game's compressed format.", "brush!:draw, clay, inflate, blob, smooth, flatten, scrape, pinch, crease, grab or layer|points!:x y z centres, several for a stroke|radius#:Brush radius in units, default 1|strength#:0 to 1, default 0.5|mirror:x, y, z or none|delta:x y z move for grab|subtract?:Invert the brush|mesh#:Mesh number, default 0|call#:Draw call, default 0" }
};

const wchar_t* const models::model_kind_names [ model_kind_count ] = { L"group", L"mesh", L"material", L"body", L"lod", L"bone", L"attachment", L"hitboxset", L"hitbox", L"physics", L"animation", L"sequence" };

void models::list_model_fields ( const assets::kv3_tree& tree, int32_t node, mcp_args::mcp_output& text, int32_t limit ) {

	base::list < int32_t > items;
	base::list < base::text > paths;
	int32_t lines = 0;

	items.push ( node );
	paths.push ( base::text ( L"" ) );

	while ( !items.empty ( ) && lines < limit ) {

		int32_t item = items [ static_cast < size_t > ( items.count ( ) - 1 ) ];
		base::text path = paths [ static_cast < size_t > ( paths.count ( ) - 1 ) ];
		const assets::kv3_item& at = tree.items [ static_cast < size_t > ( item ) ];

		items.pop ( );
		paths.pop ( );

		if ( at.kind == assets::kv3_kind::OBJECT || at.kind == assets::kv3_kind::ARRAY ) {

			if ( at.kind == assets::kv3_kind::ARRAY && at.children.empty ( ) && path.get ( ) && *path.get ( ) ) {

				text.add ( path.get ( ) ).add ( L" = []\n" );
				lines++;

			}

			for ( int32_t k = at.children.count ( ) - 1; k >= 0; k-- ) {

				int32_t child = at.children [ static_cast < size_t > ( k ) ];
				const assets::kv3_item& part = tree.items [ static_cast < size_t > ( child ) ];
				base::writer name;

				if ( !part.alive )
					continue;

				name.add ( path.get ( ) ? path.get ( ) : L"" );

				if ( path.get ( ) && *path.get ( ) )
					name.add ( L"." );

				if ( part.keyed )
					name.add ( part.key.get ( ) );
				else
					name.number ( k );

				items.push ( child );
				paths.push ( base::text ( name.text ( ) ) );

			}

			continue;

		}

		base::writer value;

		kv3_value_text ( tree, item, value );
		text.add ( path.get ( ) && *path.get ( ) ? path.get ( ) : L"(value)" ).add ( L" = " ).add ( value.text ( ) ).add ( L'\n' );
		lines++;

	}

	if ( !items.empty ( ) )
		text.add ( L"(more fields not shown)\n" );

}

int32_t models::editor::model_field ( int32_t row, const wchar_t* path ) const {

	if ( row < 0 || row >= model_outline.count ( ) || !path || !*path )
		return -1;

	const assets::outline_item& picked = model_outline [ static_cast < size_t > ( row ) ];

	if ( picked.block < 0 || picked.node < 0 || !model.blocks [ static_cast < size_t > ( picked.block ) ].structured )
		return -1;

	const assets::kv3_tree& tree = model.blocks [ static_cast < size_t > ( picked.block ) ].tree;
	const wchar_t* cursor = path;
	int32_t at = picked.node;
	bool first = true;

	while ( *cursor && at >= 0 ) {

		wchar_t part [ 128 ] = { };
		int32_t n = 0;
		int64_t index = 0;

		while ( *cursor && *cursor != L'.' && n < 127 )
			part [ n++ ] = *cursor++;

		if ( *cursor == L'.' )
			cursor++;

		const assets::kv3_item& node = tree.items [ static_cast < size_t > ( at ) ];

		if ( node.kind == assets::kv3_kind::ARRAY && base::parse_integer ( part, index ) ) {

			at = index >= 0 && index < node.children.count ( ) ? node.children [ static_cast < size_t > ( index ) ] : -1;

		} else if ( first ) {

			int32_t found = -1;
			base::list < int32_t > stack;

			stack.push ( at );

			while ( !stack.empty ( ) && found < 0 ) {

				int32_t look = stack [ static_cast < size_t > ( stack.count ( ) - 1 ) ];

				stack.pop ( );

				if ( look != at && tree.items [ static_cast < size_t > ( look ) ].keyed && base::same_text ( tree.items [ static_cast < size_t > ( look ) ].key.get ( ), part ) )
					found = look;

				for ( int32_t k = tree.items [ static_cast < size_t > ( look ) ].children.count ( ) - 1; k >= 0; k-- )
					stack.push ( tree.items [ static_cast < size_t > ( look ) ].children [ static_cast < size_t > ( k ) ] );

			}

			at = found;

		} else
			at = assets::tree_child ( tree, at, part );

		first = false;

	}

	return at;

}

int32_t models::editor::mcp_tool_count ( ) const {

	return model_mcp_count;

}

const plugin::mcp_tool_info* models::editor::mcp_tool ( int32_t index ) const {

	return index >= 0 && index < model_mcp_count ? &model_mcp_tools [ index ] : nullptr;

}

bool models::editor::mcp_call ( int32_t index, const plugin::mcp_argument* args, int32_t count, wchar_t* out, int32_t room ) {

	sync ( );

	if ( !model_archive_override && model_local_archive.ready )
		model_archive_override = &model_local_archive;

	mcp_args::mcp_output text;
	bool ok = true;

	auto fail = [ & ] ( const wchar_t* why ) {

		text.add ( why ).add ( L'\n' );
		ok = false;

	};

	auto stats = [ & ] ( ) {

		text.add ( L"model " ).add ( model.path.get ( ) ).add ( model_steps.at ? L", unsaved edits" : L"" ).add ( L'\n' );
		text.number ( model_mesh.vertices.count ( ) ).add ( L" vertices, " ).number ( model_mesh.indices.count ( ) / 3 ).add ( L" triangles, " ).number ( model_mesh.parts.count ( ) ).add ( L" draw parts, " ).number ( model_mesh.bones.count ( ) ).add ( L" bones, " ).number ( model_mesh.lod_count ).add ( L" LODs, " ).number ( model_mesh.mesh_groups.count ( ) ).add ( L" mesh groups, " ).number ( model_mesh.material_groups.count ( ) ).add ( L" material groups, " ).number ( model.blocks.count ( ) ).add ( L" blocks, " ).number ( model_outline.count ( ) ).add ( L" outline rows\n" );

		float low [ 3 ];
		float high [ 3 ];

		assets::view_to_source ( model_mesh.low, low );
		assets::view_to_source ( model_mesh.high, high );
		text.add ( L"bounds in model units (x forward, y left, z up): x " ).fixed ( low [ 0 ], 2 ).add ( L" to " ).fixed ( high [ 0 ], 2 ).add ( L", y " ).fixed ( base::min ( low [ 1 ], high [ 1 ] ), 2 ).add ( L" to " ).fixed ( base::max ( low [ 1 ], high [ 1 ] ), 2 ).add ( L", z " ).fixed ( low [ 2 ], 2 ).add ( L" to " ).fixed ( high [ 2 ], 2 ).add ( L'\n' );

	};

	if ( index >= 3 && index != 10 && !model_open ) {

		fail ( L"No model is open. Call model_open first." );
		base::copy_text ( text.text ( ), out, room );

		return false;

	}

	switch ( index ) {

		case 0: {

			const wchar_t* path = mcp_args::mcp_text ( args, count, L"path" );

			if ( !path || !model_local_archive.open ( path ) ) {

				fail ( L"That archive could not be opened." );

				break;

			}

			model_archive_override = &model_local_archive;
			model_stage.forget ( );

			int32_t found = 0;

			for ( const assets::asset_entry& entry : model_local_archive.files.entries )
				found += base::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) ? 1 : 0;

			text.add ( L"Opened " ).add ( path ).add ( L": " ).number ( model_local_archive.files.entries.count ( ) ).add ( L" files, " ).number ( found ).add ( L" models." );

			break;

		}

		case 1: {

			services::archive_access* archive = archive_service ( );
			const wchar_t* filter = mcp_args::mcp_text ( args, count, L"filter" );
			int32_t limit = base::clamp ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"limit", 100.0 ) ), 1, model_mcp_list_limit );
			int32_t shown = 0;

			if ( !archive || !archive->archive ( ) ) {

				fail ( L"No archive is open. Call model_archive first." );

				break;

			}

			for ( const assets::asset_entry& entry : archive->archive ( )->entries ) {

				if ( shown >= limit )
					break;

				if ( !base::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) || ( filter && *filter && !base::contains_folded ( entry.path.get ( ), filter ) ) )
					continue;

				text.add ( entry.path.get ( ) ).add ( L'\n' );
				shown++;

			}

			text.add ( L"listed " ).number ( shown ).add ( shown >= limit ? L" (limit reached)" : L"" );

			break;

		}

		case 2: {

			const wchar_t* path = mcp_args::mcp_text ( args, count, L"path" );
			services::archive_access* archive = archive_service ( );
			int32_t entry = -1;
			bool opened = false;

			if ( !path || !*path ) {

				fail ( L"Give a path." );

				break;

			}

			if ( archive && archive->archive ( ) )
				entry = archive->find ( base::writer ( ).add ( path ).add ( base::ends_with_folded ( path, L"_c" ) ? L"" : L"_c" ).text ( ) );

			if ( entry >= 0 )
				opened = open_model_entry ( entry );
			else {

				base::list < uint8_t > bytes;
				const wchar_t* game = disk::game_path_start ( path );

				if ( disk::read_bytes_from_disk ( path, bytes ) )
					opened = open_model_bytes ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), game ? game : path );

			}

			if ( !opened ) {

				fail ( model_problem.get ( ) && *model_problem.get ( ) ? model_problem.get ( ) : L"That model could not be found in the archive or on disk." );

				break;

			}

			model_steps.clear ( );
			stats ( );

			break;

		}

		case 3: {

			const wchar_t* kind = mcp_args::mcp_text ( args, count, L"kind" );
			const wchar_t* filter = mcp_args::mcp_text ( args, count, L"filter" );
			int32_t shown = 0;

			for ( int32_t r = 0; r < model_outline.count ( ) && shown < model_mcp_list_limit; r++ ) {

				const assets::outline_item& item = model_outline [ static_cast < size_t > ( r ) ];
				int32_t kind_index = static_cast < int32_t > ( item.kind );
				const wchar_t* kind_name = kind_index >= 0 && kind_index < model_kind_count ? model_kind_names [ kind_index ] : L"?";

				if ( ( kind && *kind && !base::same_text ( kind, kind_name ) ) || ( filter && *filter && !base::contains_folded ( item.name.get ( ), filter ) ) )
					continue;

				text.number ( r ).add ( L"  " );

				for ( int32_t d = 0; d < item.depth && d < 24; d++ )
					text.add ( L"  " );

				text.add ( kind_name ).add ( L"  " ).add ( item.name.get ( ) ? item.name.get ( ) : L"" );

				if ( item.count > 0 )
					text.add ( L"  (" ).number ( item.count ).add ( L")" );

				text.add ( L'\n' );
				shown++;

			}

			text.add ( L"rows " ).number ( shown ).add ( shown >= model_mcp_list_limit ? L" (limit reached, use kind or filter)" : L"" );

			break;

		}

		case 4: {

			int32_t row = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"row", -1.0 ) );

			if ( row < 0 || row >= model_outline.count ( ) || model_outline [ static_cast < size_t > ( row ) ].block < 0 || model_outline [ static_cast < size_t > ( row ) ].node < 0 ) {

				fail ( L"That row has no fields. model_outline lists the rows." );

				break;

			}

			const assets::outline_item& item = model_outline [ static_cast < size_t > ( row ) ];

			outline_pick = row;
			list_model_fields ( model.blocks [ static_cast < size_t > ( item.block ) ].tree, item.node, text, model_field_line_limit );

			break;

		}

		case 5: {

			int32_t row = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"row", -1.0 ) );
			const wchar_t* field = mcp_args::mcp_text ( args, count, L"field" );
			const wchar_t* value = mcp_args::mcp_text ( args, count, L"value" );
			int32_t item = model_field ( row, field );

			if ( item < 0 ) {

				fail ( L"That field is not under the row. model_fields lists them." );

				break;

			}

			int32_t block = model_outline [ static_cast < size_t > ( row ) ].block;

			if ( !model_set_value ( block, item, value ? value : L"", base::writer ( ).add ( L"Set " ).add ( field ).text ( ) ) ) {

				fail ( L"That value does not fit the field." );

				break;

			}

			base::writer now;

			kv3_value_text ( model.blocks [ static_cast < size_t > ( block ) ].tree, item, now );
			text.add ( field ).add ( L" = " ).add ( now.text ( ) );

			break;

		}

		case 6: stats ( ); break;

		case 7: {

			const wchar_t* filter = mcp_args::mcp_text ( args, count, L"filter" );

			for ( int32_t b = 0; b < model_mesh.bones.count ( ); b++ ) {

				const assets::model_bone& bone = model_mesh.bones [ static_cast < size_t > ( b ) ];

				if ( filter && *filter && !base::contains_folded ( bone.name.get ( ), filter ) )
					continue;

				float world [ 3 ];
				float axes [ 3 ] [ 3 ];
				const float local_y [ 3 ] = { -bone.world [ 8 ], -bone.world [ 9 ], -bone.world [ 10 ] };

				assets::view_to_source ( bone.world + 12, world );
				assets::view_to_source ( bone.world, axes [ 0 ] );
				assets::view_to_source ( local_y, axes [ 1 ] );
				assets::view_to_source ( bone.world + 4, axes [ 2 ] );
				text.number ( b ).add ( L"  " ).add ( bone.name.get ( ) ).add ( L"  parent " ).number ( bone.parent ).add ( L"  at " ).fixed ( bone.position [ 0 ], 3 ).add ( L" " ).fixed ( bone.position [ 1 ], 3 ).add ( L" " ).fixed ( bone.position [ 2 ], 3 ).add ( L"  model " ).fixed ( world [ 0 ], 2 ).add ( L" " ).fixed ( world [ 1 ], 2 ).add ( L" " ).fixed ( world [ 2 ], 2 );

				for ( int32_t a = 0; a < 3; a++ ) {

					text.add ( a == 0 ? L"  axes " : L" / " );

					for ( int32_t k = 0; k < 3; k++ )
						text.add ( k ? L" " : L"" ).fixed ( axes [ a ] [ k ], 3 );

				}

				text.add ( L'\n' );

			}

			break;

		}

		case 8: text.add ( model_undo ( ) ? L"Undone." : L"Nothing to undo." ); break;

		case 9: text.add ( model_redo ( ) ? L"Redone." : L"Nothing to redo." ); break;

		case 10: {

			text.add ( model_steps.at == 0 ? L"> " : L"  " ).add ( L"Opened\n" );

			for ( int32_t k = 0; k < model_steps.steps.count ( ); k++ )
				text.add ( k + 1 == model_steps.at ? L"> " : L"  " ).add ( model_steps.steps [ static_cast < size_t > ( k ) ].label.get ( ) ).add ( L'\n' );

			break;

		}

		case 11:
		case 12: {

			const wchar_t* folder = mcp_args::mcp_text ( args, count, L"folder" );
			base::writer path;
			assets::editable_compare compared;

			if ( !folder || !model_output_path ( folder, model.path.get ( ), path ) ) {

				fail ( L"Give a folder." );

				break;

			}

			if ( index == 11 && !save_model_to ( model, path.text ( ) ) ) {

				fail ( L"The file could not be written." );

				break;

			}

			bool same = verify_saved_model ( model, path.text ( ), compared );

			text.add ( index == 11 ? L"Wrote " : L"Checked " ).add ( path.text ( ) ).add ( L'\n' );
			text.add ( same ? L"Reloaded identically: " : L"Differs after reload: " ).number ( compared.blocks ).add ( L" blocks, " ).number ( compared.differing ).add ( L" differing." );
			ok = same;

			break;

		}

		case 13: {

			int32_t row = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"row", -1.0 ) );

			if ( !model_fit_hitbox ( row ) ) {

				fail ( L"That row is not a hitbox, or no vertices are weighted to its bone." );

				break;

			}

			outline_pick = row;
			list_model_fields ( model.blocks [ static_cast < size_t > ( model_outline [ static_cast < size_t > ( row ) ].block ) ].tree, model_outline [ static_cast < size_t > ( row ) ].node, text, 12 );

			break;

		}

		case 14: {

			const wchar_t* filter = mcp_args::mcp_text ( args, count, L"filter" );

			for ( const assets::anim_clip& clip : model_anims.clips ) {

				if ( filter && *filter && !base::contains_folded ( clip.name.get ( ), filter ) )
					continue;

				text.add ( clip.name.get ( ) ).add ( L"  " ).number ( clip.frames ).add ( L" frames at " ).fixed ( clip.fps, 1 ).add ( L" fps" ).add ( clip.looping ? L", loops" : L"" ).add ( clip.delta ? L", delta" : L"" ).add ( L'\n' );

			}

			text.number ( model_anims.clips.count ( ) ).add ( L" clips" );

			break;

		}

		case 15: {

			const wchar_t* name = mcp_args::mcp_text ( args, count, L"clip" );
			const wchar_t* filter = mcp_args::mcp_text ( args, count, L"filter" );
			int32_t frame = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"frame", 0.0 ) );

			if ( !name || !*name ) {

				model_pick_animation ( -1 );
				text.add ( L"Back to the bind pose." );

				break;

			}

			int32_t clip = model_clip_index ( name );

			if ( clip < 0 ) {

				fail ( L"The model has no clip with that name. model_animations lists them." );

				break;

			}

			const assets::anim_clip& chosen = model_anims.clips [ static_cast < size_t > ( clip ) ];

			model_pick_animation ( clip );
			model_anim_playing = false;
			model_anim_time = static_cast < double > ( base::clamp ( frame, 0, base::max ( chosen.frames - 1, 0 ) ) ) / static_cast < double > ( chosen.fps > 0.0f ? chosen.fps : 30.0f );
			advance_model_animation ( );
			text.add ( chosen.name.get ( ) ).add ( L" frame " ).number ( model_anim_frame ).add ( L" of " ).number ( chosen.frames ).add ( L'\n' );

			for ( int32_t b = 0; b < model_mesh.bones.count ( ); b++ ) {

				const wchar_t* bone = model_mesh.bones [ static_cast < size_t > ( b ) ].name.get ( );
				const float* world = bone_world ( b );

				if ( filter && *filter && !base::contains_folded ( bone, filter ) )
					continue;

				text.add ( bone ).add ( L"  " ).fixed ( world [ 12 ], 3 ).add ( L" " ).fixed ( world [ 13 ], 3 ).add ( L" " ).fixed ( world [ 14 ], 3 ).add ( L'\n' );

			}

			break;

		}

		case 16: {

			const wchar_t* filter = mcp_args::mcp_text ( args, count, L"filter" );
			int32_t limit = base::clamp ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"limit", 40.0 ) ), 1, model_mcp_list_limit );
			base::list < base::text > found;
			base::list < int32_t > matched;

			model_find_game_clips ( filter, limit, found, matched );

			for ( int32_t k = 0; k < found.count ( ); k++ )
				text.add ( found [ static_cast < size_t > ( k ) ].get ( ) ).add ( L"  " ).number ( matched [ static_cast < size_t > ( k ) ] ).add ( L" bones match\n" );

			text.number ( found.count ( ) ).add ( found.count ( ) >= limit ? L" clips (limit reached)" : L" clips" );

			break;

		}

		case 17: {

			const wchar_t* path = mcp_args::mcp_text ( args, count, L"path" );
			const wchar_t* filter = mcp_args::mcp_text ( args, count, L"filter" );
			int32_t frame = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"frame", 0.0 ) );

			if ( !model_play_game_clip ( path ) ) {

				fail ( L"That clip could not be played: it is not in the archive, or none of its skeletons share bones with this model." );

				break;

			}

			base::text clip_name;
			int32_t clip_frames = 0;
			float clip_fps = 30.0f;
			bool clip_loops = true;
			int32_t mapped = 0;

			model_current_clip ( clip_name, clip_frames, clip_fps, clip_loops );

			for ( int32_t bone : model_game_map )
				mapped += bone >= 0 ? 1 : 0;

			model_anim_playing = false;
			model_anim_time = static_cast < double > ( base::clamp ( frame, 0, base::max ( clip_frames - 1, 0 ) ) ) / static_cast < double > ( clip_fps );
			advance_model_animation ( );
			text.add ( clip_name.get ( ) ).add ( L": skeleton " ).add ( model_game_clip.parts [ static_cast < size_t > ( model_game_part ) ].skeleton.get ( ) ).add ( L", " ).number ( mapped ).add ( L" of " ).number ( model_game_map.count ( ) ).add ( L" tracks on model bones, frame " ).number ( model_anim_frame ).add ( L" of " ).number ( clip_frames ).add ( L" at " ).fixed ( clip_fps, 1 ).add ( L" fps\n" );

			for ( int32_t b = 0; b < model_mesh.bones.count ( ); b++ ) {

				const wchar_t* bone = model_mesh.bones [ static_cast < size_t > ( b ) ].name.get ( );
				const float* world = bone_world ( b );

				if ( filter && *filter && !base::contains_folded ( bone, filter ) )
					continue;

				text.add ( bone ).add ( L"  " ).fixed ( world [ 12 ], 3 ).add ( L" " ).fixed ( world [ 13 ], 3 ).add ( L" " ).fixed ( world [ 14 ], 3 ).add ( L'\n' );

			}

			break;

		}

		case 18: {

			int32_t mesh = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", -1.0 ) );
			float offset [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"x", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"y", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"z", 0.0 ) ) };
			float scale = static_cast < float > ( mcp_args::mcp_number ( args, count, L"scale", 1.0 ) );

			if ( !model_transform_mesh ( mesh, offset, scale ) ) {

				fail ( L"That mesh could not be edited. Mesh numbers start at 0 and the mesh needs float positions." );

				break;

			}

			stats ( );

			break;

		}

		case 19: {

			int32_t row = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"row", -1.0 ) );
			const wchar_t* path = mcp_args::mcp_text ( args, count, L"path" );

			if ( !path || !*path ) {

				model_stop_effect ( );
				text.add ( L"Stopped." );

				break;

			}

			if ( !model_play_effect ( row, path ) ) {

				fail ( L"The effect could not be played. The row must be an attachment and the path a particle system in the archive or on disk." );

				break;

			}

			outline_pick = row;

			int32_t particles = 0;
			float point [ 3 ] = { };
			float source [ 3 ] = { };

			if ( model_attachment_point ( row, point ) ) {

				view_to_source ( point, source );

				for ( int32_t i = 0; i < 3; i++ ) {

					model_effect.control [ 0 ] [ i ] = source [ i ];
					model_effect.control_base [ 0 ] [ i ] = source [ i ];

				}

				text.add ( L"Attachment at " ).fixed ( source [ 0 ], 2 ).add ( L" " ).fixed ( source [ 1 ], 2 ).add ( L" " ).fixed ( source [ 2 ], 2 ).add ( L" (Source axes)\n" );

			}

			float center [ 3 ] = { };
			float reach = 0.0f;
			float size = 0.0f;

			for ( int32_t k = 0; k < 120; k++ ) {

				assets::step_particle_scene ( model_effect, assets::particle_step );

				int32_t live = assets::live_particles ( model_effect );

				if ( live <= particles )
					continue;

				particles = live;

				float sum [ 3 ] = { };
				float radius_sum = 0.0f;
				int32_t counted = 0;

				for ( const assets::particle_instance& instance : model_effect.instances ) {

					for ( const assets::particle& item : instance.particles ) {

						if ( item.dead )
							continue;

						for ( int32_t i = 0; i < 3; i++ )
							sum [ i ] += item.position [ i ];

						radius_sum += item.radius;
						counted++;

					}

				}

				for ( int32_t i = 0; i < 3 && counted; i++ )
					center [ i ] = sum [ i ] / static_cast < float > ( counted );

				size = counted ? radius_sum / static_cast < float > ( counted ) : 0.0f;
				reach = 0.0f;

				for ( const assets::particle_instance& instance : model_effect.instances )
					for ( const assets::particle& item : instance.particles )
						if ( !item.dead )
							reach = base::max ( reach, math::sqrt ( ( item.position [ 0 ] - center [ 0 ] ) * ( item.position [ 0 ] - center [ 0 ] ) + ( item.position [ 1 ] - center [ 1 ] ) * ( item.position [ 1 ] - center [ 1 ] ) + ( item.position [ 2 ] - center [ 2 ] ) * ( item.position [ 2 ] - center [ 2 ] ) ) );

			}

			assets::reset_particle_scene ( model_effect );
			text.add ( L"Playing " ).add ( path ).add ( L" on " ).add ( model_outline [ static_cast < size_t > ( row ) ].name.get ( ) ).add ( L": " ).number ( model_effect.entries.count ( ) ).add ( L" systems, up to " ).number ( particles ).add ( L" live particles in the first 120 steps" );

			if ( particles > 0 )
				text.add ( L", centered at " ).fixed ( center [ 0 ], 2 ).add ( L" " ).fixed ( center [ 1 ], 2 ).add ( L" " ).fixed ( center [ 2 ], 2 ).add ( L" within " ).fixed ( reach, 2 ).add ( L", mean radius " ).fixed ( size, 2 );

			text.add ( L"." );

			break;

		}

		case 20: {

			const wchar_t* rule = mcp_args::mcp_text ( args, count, L"rule" );
			const wchar_t* add = mcp_args::mcp_text ( args, count, L"add" );
			double value = mcp_args::mcp_number ( args, count, L"value", 0.0 );

			if ( rule && base::same_text ( rule, L"clear" ) ) {

				model_selection.clear ( );
				redraw ( 2 );

			} else if ( rule && ( base::same_text ( rule, L"mesh" ) || base::same_text ( rule, L"above" ) || base::same_text ( rule, L"below" ) || base::same_text ( rule, L"grow" ) ) )
				model_select_rule ( rule, value, base::same_text ( rule, L"grow" ) || ( add && base::same_text ( add, L"true" ) ) );
			else {

				fail ( L"Unknown rule. Use mesh, above, below, grow or clear." );

				break;

			}

			text.number ( model_selection.count ( ) ).add ( L" vertices selected" );

			break;

		}

		case 21: {

			float offset [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"x", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"y", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"z", 0.0 ) ) };

			if ( !model_move_selection ( offset, static_cast < float > ( mcp_args::mcp_number ( args, count, L"scale", 1.0 ) ) ) ) {

				fail ( L"Nothing was moved: select vertices with model_select first." );

				break;

			}

			text.add ( L"Moved " ).number ( model_selection.count ( ) ).add ( L" vertices." );

			break;

		}

		case 22: {

			int32_t before = count_live_triangles ( model_mesh );
			int32_t removed = model_delete_faces ( );

			if ( removed <= 0 ) {

				fail ( L"No faces have all three corners selected." );

				break;

			}

			text.add ( L"Deleted " ).number ( removed ).add ( L" faces; triangles drawn " ).number ( before ).add ( L" -> " ).number ( count_live_triangles ( model_mesh ) );

			break;

		}

		case 23: {

			int32_t bone = model_bone_index ( mcp_args::mcp_text ( args, count, L"bone" ) );
			int32_t bound = bone >= 0 ? model_bind_selection ( bone ) : 0;

			if ( bound <= 0 ) {

				fail ( bone < 0 ? L"The model has no bone with that name." : L"Nothing was bound: select vertices first; the mesh needs blend indices and a bone remapping table." );

				break;

			}

			text.add ( L"Bound " ).number ( bound ).add ( L" vertices to " ).add ( model_mesh.bones [ static_cast < size_t > ( bone ) ].name.get ( ) );

			break;

		}

		case 24: {

			int32_t limit = base::clamp ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"limit", 40.0 ) ), 1, model_mcp_list_limit );
			base::list < int32_t > touched;
			base::list < float > summed;

			for ( int32_t b = 0; b < model_mesh.bones.count ( ); b++ ) {

				touched.push ( 0 );
				summed.push ( 0.0f );

			}

			for ( const assets::model_vertex& vertex : model_mesh.vertices ) {

				for ( int32_t k = 0; k < 4; k++ ) {

					int32_t bone = vertex.bones [ k ];

					if ( vertex.weights [ k ] <= 0.0f || bone >= model_mesh.bones.count ( ) )
						continue;

					touched [ static_cast < size_t > ( bone ) ]++;
					summed [ static_cast < size_t > ( bone ) ] += vertex.weights [ k ];

				}

			}

			for ( int32_t shown = 0; shown < limit; shown++ ) {

				int32_t best = -1;

				for ( int32_t b = 0; b < summed.count ( ); b++ )
					if ( summed [ static_cast < size_t > ( b ) ] > 0.0f && ( best < 0 || summed [ static_cast < size_t > ( b ) ] > summed [ static_cast < size_t > ( best ) ] ) )
						best = b;

				if ( best < 0 )
					break;

				text.add ( model_mesh.bones [ static_cast < size_t > ( best ) ].name.get ( ) ).add ( L"  " ).number ( touched [ static_cast < size_t > ( best ) ] ).add ( L" vertices, weight " ).fixed ( summed [ static_cast < size_t > ( best ) ], 1 ).add ( L'\n' );
				summed [ static_cast < size_t > ( best ) ] = 0.0f;

			}

			break;

		}

		case 25: {

			int32_t bone = model_bone_index ( mcp_args::mcp_text ( args, count, L"bone" ) );
			const wchar_t* mode = mcp_args::mcp_text ( args, count, L"mode" );
			float source [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"x", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"y", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"z", 0.0 ) ) };
			float view [ 3 ] = { };

			source_to_view ( source, view );

			if ( mode && base::same_text ( mode, L"aim" ) ) {

				base::writer note;

				ok = model_solve_aim ( bone, static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"chain", 3.0 ) ), mcp_args::mcp_text ( args, count, L"attachment" ), view, note );

				if ( !ok )
					fail ( note.text ( ) );
				else
					text.add ( note.text ( ) );

				break;

			}

			if ( !model_solve_ik ( bone, view, mode && base::same_text ( mode, L"look_at" ) ) ) {

				fail ( L"IK failed: check the bone name; two_bone needs a bone with a parent and grandparent." );

				break;

			}

			const float* world = bone_world ( bone );
			float back [ 3 ] = { };

			view_to_source ( world + 12, back );
			text.add ( model_mesh.bones [ static_cast < size_t > ( bone ) ].name.get ( ) ).add ( L" now at " ).fixed ( back [ 0 ], 3 ).add ( L" " ).fixed ( back [ 1 ], 3 ).add ( L" " ).fixed ( back [ 2 ], 3 ).add ( L" (Source axes)" );

			break;

		}

		case 26:
		case 27: {

			bool opened = index == 26 ? model_open_graph ( mcp_args::mcp_text ( args, count, L"path" ) ) : model_set_graph_value ( mcp_args::mcp_text ( args, count, L"parameter" ), mcp_args::mcp_text ( args, count, L"value" ) );

			if ( !opened ) {

				fail ( index == 26 ? L"That graph could not be read from the archive or disk." : L"No graph is open, or it has no parameter with that name." );

				break;

			}

			text.add ( L"parameters:" );

			for ( int32_t p = 0; p < model_graph.parameters.count ( ); p++ ) {

				const wchar_t* value = model_graph_values.text [ static_cast < size_t > ( p ) ].get ( );

				text.add ( L" " ).add ( model_graph.parameters [ static_cast < size_t > ( p ) ].get ( ) ).add ( L"=" ).add ( value && *value ? value : L"-" );

			}

			text.add ( L"\nactive:" );

			for ( int32_t node : model_graph_active ) {

				const wchar_t* path = model_graph.nodes [ static_cast < size_t > ( node ) ].path.get ( );

				text.add ( L" > " ).add ( model_graph.nodes [ static_cast < size_t > ( node ) ].kind.get ( ) );

				if ( path && *path )
					text.add ( L" (" ).add ( path ).add ( L")" );

			}

			const wchar_t* clip_path = assets::graph_clip_path ( model_graph, model_graph_values, model_graph_clip );

			text.add ( L"\nclip: " ).add ( clip_path ? clip_path : L"none" ).add ( model_game_active ? L", playing on the model" : L", not playable on this model" );

			break;

		}

		case 28: {

			int32_t bone = model_bone_index ( mcp_args::mcp_text ( args, count, L"bone" ) );
			float axis [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"x", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"y", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"z", 0.0 ) ) };

			base::list < float > before = model_pose_world;

			if ( !model_rotate_clip_bone ( bone, axis, static_cast < float > ( mcp_args::mcp_number ( args, count, L"degrees", 0.0 ) ) ) ) {

				fail ( L"Nothing was edited: play a game clip first (model_game_clip), and name a bone the clip animates." );

				break;

			}

			advance_model_animation ( );

			float moved = 0.0f;
			int32_t moved_bones = 0;

			for ( int32_t b = 0; b < model_mesh.bones.count ( ) && before.count ( ) == model_pose_world.count ( ); b++ ) {

				float d [ 3 ] = { model_pose_world [ static_cast < size_t > ( b * 16 + 12 ) ] - before [ static_cast < size_t > ( b * 16 + 12 ) ], model_pose_world [ static_cast < size_t > ( b * 16 + 13 ) ] - before [ static_cast < size_t > ( b * 16 + 13 ) ], model_pose_world [ static_cast < size_t > ( b * 16 + 14 ) ] - before [ static_cast < size_t > ( b * 16 + 14 ) ] };
				float distance = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

				moved = base::max ( moved, distance );
				moved_bones += distance > 0.001f ? 1 : 0;

			}

			text.add ( L"Rotated " ).add ( model_mesh.bones [ static_cast < size_t > ( bone ) ].name.get ( ) ).add ( L" in " ).add ( model_game_path.get ( ) ).add ( L"; at frame " ).number ( model_anim_frame ).add ( L" " ).number ( moved_bones ).add ( L" bones moved, up to " ).fixed ( moved, 2 ).add ( L" units" );

			break;

		}

		case 29: {

			base::writer note;

			ok = model_save_clip ( mcp_args::mcp_text ( args, count, L"folder" ), note );
			text.add ( note.text ( ) );

			break;

		}

		case 30: {

			int32_t row = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"row", -1.0 ) );
			float offset [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"x", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"y", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"z", 0.0 ) ) };

			if ( !model_transform_physics ( row, offset, static_cast < float > ( mcp_args::mcp_number ( args, count, L"scale", 1.0 ) ) ) ) {

				fail ( L"That row is not a physics part with hulls, spheres or capsules." );

				break;

			}

			text.add ( L"Transformed " ).add ( model_outline [ static_cast < size_t > ( row ) ].name.get ( ) );

			break;

		}

		case 31: {

			base::writer report;

			if ( !model_buffer_report ( report ) )
				fail ( L"The open model has no readable mesh buffers." );
			else
				text.add ( report.text ( ) );

			break;

		}

		case 32:
		case 33:
		case 34:
		case 35:
		case 36:
		case 37: {

			const int32_t ops [ 6 ] = { 0, 1, 2, 3, 4, 5 };
			const wchar_t* first_keys [ 6 ] = { L"bone", L"name", L"bone", L"bone", L"bone", L"name" };
			const wchar_t* second_keys [ 6 ] = { L"name", L"parent", L"parent", L"", L"", L"bone" };
			const wchar_t* number_keys [ 6 ] = { L"x", L"y", L"z", L"rx", L"ry", L"rz" };
			int32_t pick = index - 32;
			float values [ 6 ] = { };
			int32_t given = 0;
			const wchar_t* first_text = mcp_args::mcp_text ( args, count, first_keys [ pick ] );
			const wchar_t* second_text = *second_keys [ pick ] ? mcp_args::mcp_text ( args, count, second_keys [ pick ] ) : nullptr;
			base::text first ( first_text ? first_text : L"" );
			base::text second ( second_text ? second_text : L"" );

			for ( int32_t k = 0; k < 6; k++ ) {

				const wchar_t* number = mcp_args::mcp_text ( args, count, number_keys [ k ] );

				values [ k ] = static_cast < float > ( mcp_args::mcp_number ( args, count, number_keys [ k ], 0.0 ) );

				if ( number && *number )
					given = k + 1;

			}

			if ( pick == 4 && given < 3 )
				given = 3;

			if ( given > 3 && given < 6 )
				given = 6;

			base::writer note;

			ok = model_skeleton_edit ( ops [ pick ], first.get ( ), second.get ( ), values, given, note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 39: {

			const wchar_t* from = mcp_args::mcp_text ( args, count, L"from" );
			base::writer note;

			ok = model_hull_edit ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"row", -1.0 ) ), from && base::same_text ( from, L"selection" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 40: {

			base::writer report;

			if ( !model_joint_report ( report ) )
				fail ( L"The open model has no physics data." );
			else
				text.add ( report.text ( ) );

			break;

		}

		case 41: {

			const wchar_t* op = mcp_args::mcp_text ( args, count, L"op" );
			const float limits [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"swing", 15.0 ) / 57.2957795 ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"twist_min", -30.0 ) / 57.2957795 ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"twist_max", 30.0 ) / 57.2957795 ) };
			base::writer note;

			ok = model_joint_edit ( op ? op : L"", static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"index", -1.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"body1", -1.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"body2", -1.0 ) ), limits, note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 42: {

			base::writer note;

			ok = model_ragdoll ( static_cast < float > ( mcp_args::mcp_number ( args, count, L"seconds", 2.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 43:
		case 44: {

			const wchar_t* path = mcp_args::mcp_text ( args, count, L"path" );
			base::writer note;

			ok = index == 43 ? model_export_gltf ( path, note ) : model_import_gltf ( path, note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 45: {

			const wchar_t* op = mcp_args::mcp_text ( args, count, L"op" );
			const wchar_t* bone_text = mcp_args::mcp_text ( args, count, L"bone" );
			int32_t bone = bone_text && *bone_text ? model_bone_index ( bone_text ) : -1;
			int32_t frame = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"frame", -1.0 ) );
			base::writer note;

			if ( op && base::same_text ( op, L"clear" ) )
				ok = model_clear_keys ( bone, frame, note );
			else if ( bone < 0 ) {

				ok = false;
				note.add ( L"A key needs a bone name from model_bones." );

			} else {

				const float degrees [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"rx", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"ry", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"rz", 0.0 ) ) };
				const float shift [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"tx", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"ty", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"tz", 0.0 ) ) };

				ok = model_set_key ( bone, frame, degrees, shift, note );

			}

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 46: {

			base::writer report;

			model_key_report ( report );
			text.add ( report.text ( ) );

			break;

		}

		case 47: {

			base::writer note;

			ok = model_retarget_clip ( mcp_args::mcp_text ( args, count, L"template" ), mcp_args::mcp_text ( args, count, L"folder" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 48: {

			base::writer note;

			ok = model_new_clip ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"frames", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"fps", 30.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 49: {

			const wchar_t* mode = mcp_args::mcp_text ( args, count, L"mode" );
			bool viewmodel = mode && base::same_text ( mode, L"viewmodel" );
			float fov = static_cast < float > ( mcp_args::mcp_number ( args, count, L"fov", 68.0 ) );
			const wchar_t* eye_keys [ 3 ] = { L"x", L"y", L"z" };

			for ( int32_t k = 0; k < 3; k++ )
				model_viewmodel_eye [ k ] = static_cast < float > ( mcp_args::mcp_number ( args, count, eye_keys [ k ], model_viewmodel_eye [ k ] ) );

			if ( viewmodel && model_viewmodel_camera )
				model_set_viewmodel_camera ( false, fov );

			model_set_viewmodel_camera ( viewmodel, fov );
			text.add ( viewmodel ? L"Viewmodel camera at the eye, looking along +X" : L"Orbit camera" );

			break;

		}

		case 50: {

			const wchar_t* path = mcp_args::mcp_text ( args, count, L"path" );
			base::writer note;

			ok = model_turntable_begin ( path, static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"frames", 72.0 ) ), path && base::ends_with_folded ( path, L".mp4" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 51: {

			base::writer note;

			ok = model_fork ( mcp_args::mcp_text ( args, count, L"path" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 52: {

			base::writer note;

			ok = model_export_vmdl ( mcp_args::mcp_text ( args, count, L"folder" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 53: {

			base::writer note;

			ok = model_save_vpk ( mcp_args::mcp_text ( args, count, L"path" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 54: {

			base::writer report;

			if ( !model_diff_report ( report ) )
				fail ( L"No model is open." );
			else
				text.add ( report.text ( ) );

			break;

		}

		case 55: {

			base::writer report;

			if ( !model_check_report ( report ) )
				fail ( L"No model is open." );
			else
				text.add ( report.text ( ) );

			break;

		}

		case 60:
		case 61: {

			base::writer note;

			if ( index == 60 )
				ok = model_new_from_template ( mcp_args::mcp_text ( args, count, L"template" ), mcp_args::mcp_text ( args, count, L"path" ), note );
			else
				ok = model_preset ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"path" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 80: {

			base::writer note;
			const wchar_t* fresh = mcp_args::mcp_text ( args, count, L"fresh" );

			ok = model_paint ( mcp_args::mcp_text ( args, count, L"spec" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"size", 2048.0 ) ), fresh && ( base::same_text ( fresh, L"true" ) || base::same_text ( fresh, L"1" ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 79: {

			base::writer note;
			const wchar_t* only = mcp_args::mcp_text ( args, count, L"only" );

			ok = model_body ( mcp_args::mcp_text ( args, count, L"spec" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", 0.0 ) ), only && ( base::same_text ( only, L"true" ) || base::same_text ( only, L"1" ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"margin", 0.02 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 77: {

			base::writer note;
			studio_request request;
			const wchar_t* theme = mcp_args::mcp_text ( args, count, L"theme" );
			const wchar_t* animate = mcp_args::mcp_text ( args, count, L"animate" );
			const wchar_t* finishes = mcp_args::mcp_text ( args, count, L"finishes" );

			request.width = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"width", 1920.0 ) );
			request.height = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"height", 1080.0 ) );
			request.samples = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"samples", 128.0 ) );
			request.bounces = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"bounces", 4.0 ) );
			request.frames = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"frames", 1.0 ) );
			request.first_frame = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"first", 0.0 ) );
			request.frame_step = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"step", 1.0 ) );
			request.yaw = static_cast < float > ( mcp_args::mcp_number ( args, count, L"yaw", 35.0 ) );
			request.pitch = static_cast < float > ( mcp_args::mcp_number ( args, count, L"pitch", 8.0 ) );
			request.zoom = static_cast < float > ( mcp_args::mcp_number ( args, count, L"zoom", 1.0 ) );
			request.turn = static_cast < float > ( mcp_args::mcp_number ( args, count, L"turn", 0.0 ) );
			request.field = static_cast < float > ( mcp_args::mcp_number ( args, count, L"field", 30.0 ) );
			request.exposure = static_cast < float > ( mcp_args::mcp_number ( args, count, L"exposure", 1.0 ) );
			request.focus = static_cast < float > ( mcp_args::mcp_number ( args, count, L"focus", -1.0 ) );
			request.light = theme && base::same_text ( theme, L"light" );
			request.animate = animate && ( base::same_text ( animate, L"true" ) || base::same_text ( animate, L"1" ) );

			const wchar_t* denoise = mcp_args::mcp_text ( args, count, L"denoise" );

			request.denoise = !denoise || !( base::same_text ( denoise, L"false" ) || base::same_text ( denoise, L"0" ) );

			if ( finishes )
				request.finishes = base::text ( finishes );

			ok = model_render ( mcp_args::mcp_text ( args, count, L"path" ), request, note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 78: {

			base::writer note;

			ok = model_clip_file ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"path" ), mcp_args::mcp_text ( args, count, L"folder" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 76: {

			base::writer note;
			const wchar_t* op = mcp_args::mcp_text ( args, count, L"op" );
			int32_t mesh = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) );
			int32_t call = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", 0.0 ) );

			if ( op && base::same_text ( op, L"off" ) ) {

				model_uv_mesh = -1;
				note.add ( L"UV pane closed" );

			}
			else if ( op && base::same_text ( op, L"unwrap" ) )
				ok = model_unwrap ( mesh, call, static_cast < float > ( mcp_args::mcp_number ( args, count, L"margin", 0.02 ) ), note );
			else {

				model_uv_mesh = mesh;
				model_uv_call = call;
				model_uv_revision = -1;
				note.add ( L"UV pane open" );

			}

			redraw ( 2 );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 75: {

			base::writer note;
			const wchar_t* op = mcp_args::mcp_text ( args, count, L"op" );
			int32_t node = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"node", -1.0 ) );

			if ( op && base::same_text ( op, L"fields" ) ) {

				ok = model_graph_open && node >= 0 && node < model_graph.nodes.count ( );

				if ( ok ) {

					base::list < assets::graph_field > fields;

					assets::graph_node_fields ( model_graph.tree, model_graph.nodes [ static_cast < size_t > ( node ) ].item, fields );
					note.add ( model_graph.nodes [ static_cast < size_t > ( node ) ].kind.get ( ) );

					for ( const assets::graph_field& field : fields ) {

						note.add ( L"\n" ).add ( field.key.get ( ) ).add ( L" = " );
						assets::graph_field_text ( model_graph.tree, field.item, note );

					}

					model_graph_pick = node;
					model_graph_fields_node = -1;

				} else
					note.add ( L"Open a graph and give a node number." );

			}
			else if ( op && base::same_text ( op, L"text" ) ) {

				ok = model_graph_open && node < model_graph.nodes.count ( );

				if ( ok && node < 0 ) {

					text.add ( L"graph" );

					for ( int32_t child : model_graph.tree.items [ static_cast < size_t > ( model_graph.tree.root ) ].children ) {

						const assets::kv3_item& entry = model_graph.tree.items [ static_cast < size_t > ( child ) ];

						if ( !entry.keyed || base::same_text ( entry.key.get ( ), L"m_nodes" ) || base::same_text ( entry.key.get ( ), L"m_nodePaths" ) )
							continue;

						base::list < wchar_t > kv3;

						assets::kv3_text_item ( model_graph.tree, child, 1, kv3 );
						kv3.push ( 0 );
						text.add ( L"\n" );
						text.add ( entry.key.get ( ) );
						text.add ( L" = " );
						text.add ( kv3.data ( ) );

					}

				} else if ( ok ) {

					base::list < wchar_t > kv3;

					assets::kv3_text_item ( model_graph.tree, model_graph.nodes [ static_cast < size_t > ( node ) ].item, 0, kv3 );
					kv3.push ( 0 );
					text.add ( model_graph.nodes [ static_cast < size_t > ( node ) ].kind.get ( ) );
					text.add ( L"\n" );
					text.add ( kv3.data ( ) );

				} else
					note.add ( L"Open a graph and give a node number." );

			}
			else if ( op && base::same_text ( op, L"set" ) )
				ok = model_graph_set_field ( node, mcp_args::mcp_text ( args, count, L"field" ), mcp_args::mcp_text ( args, count, L"value" ), note );
			else if ( op && base::same_text ( op, L"resource" ) )
				ok = model_graph_set_resource ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"index", -1.0 ) ), mcp_args::mcp_text ( args, count, L"value" ), note );
			else if ( op && base::same_text ( op, L"save" ) )
				ok = model_save_graph ( mcp_args::mcp_text ( args, count, L"folder" ), note );
			else {

				ok = false;
				note.add ( L"Use fields, set, resource or save." );

			}

			redraw ( 2 );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 74: {

			base::writer note;
			const wchar_t* op = mcp_args::mcp_text ( args, count, L"op" );
			int32_t bone = model_bone_index ( mcp_args::mcp_text ( args, count, L"bone" ) );

			if ( op && base::same_text ( op, L"off" ) ) {

				model_curve_bone = -1;
				note.add ( L"Curve editor closed" );

			}
			else if ( op && base::same_text ( op, L"show" ) ) {

				model_curve_bone = bone;
				ok = bone >= 0;
				note.add ( ok ? L"Curve editor open" : L"No such bone" );

			}
			else if ( op && base::same_text ( op, L"set" ) )
				ok = model_set_curve ( bone, static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"frame", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"channel", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"degrees", 0.0 ) ), note );
			else
				ok = model_curve_report ( bone, note );

			redraw ( 2 );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 72:
		case 73: {

			base::writer note;

			if ( index == 72 )
				ok = model_companion_op ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"path" ), mcp_args::mcp_text ( args, count, L"attach" ), note );
			else {

				const wchar_t* action = mcp_args::mcp_text ( args, count, L"action" );
				const wchar_t* extra = mcp_args::mcp_text ( args, count, L"extra" );
				bool verb = action && ( base::same_text ( action, L"fire" ) || base::same_text ( action, L"reload" ) || base::same_text ( action, L"draw" ) || base::same_text ( action, L"inspect" ) || base::same_text ( action, L"idle" ) );

				ok = verb ? model_viewmodel_action ( action, extra, note ) : model_viewmodel_pair ( action, extra, note );

			}

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 71: {

			base::writer note;

			ok = model_set_onion ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"step", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"count", 2.0 ) ), note );
			text.add ( note.text ( ) );

			break;

		}

		case 70: {

			base::writer note;
			const wchar_t* mode = mcp_args::mcp_text ( args, count, L"mode" );

			ok = model_blend_clip ( mcp_args::mcp_text ( args, count, L"path" ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"weight", 0.5 ) ), mode && base::same_text ( mode, L"additive" ), mcp_args::mcp_text ( args, count, L"mask" ), mcp_args::mcp_text ( args, count, L"folder" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 68:
		case 69: {

			base::writer note;
			const wchar_t* op = mcp_args::mcp_text ( args, count, L"op" );

			if ( index == 68 ) {

				bool scaling = op && base::same_text ( op, L"scale" );
				float values [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"x", scaling ? 1.0 : 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"y", scaling ? 1.0 : 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"z", scaling ? 1.0 : 0.0 ) ) };

				ok = model_root_motion ( op, values, note );

			}
			else
				ok = model_clip_events ( op, static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"index", -1.0 ) ), mcp_args::mcp_text ( args, count, L"id" ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"start", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"duration", 0.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 67: {

			base::writer note;
			const wchar_t* from = mcp_args::mcp_text ( args, count, L"from" );

			if ( !model_physics_mesh ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"row", -1.0 ) ), from && base::same_text ( from, L"selection" ), note ) )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 66: {

			base::writer note;
			const wchar_t* skeleton = mcp_args::mcp_text ( args, count, L"skeleton" );

			if ( !model_import_mesh ( mcp_args::mcp_text ( args, count, L"path" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", 0.0 ) ), !skeleton || !base::same_text ( skeleton, L"false" ), note ) )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 65: {

			base::writer note;

			if ( model_brush_at ( model_bone_index ( mcp_args::mcp_text ( args, count, L"bone" ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"vertex", -1.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"radius", 4.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"strength", 0.25 ) ), mcp_args::mcp_text ( args, count, L"subtract" ) && base::same_text ( mcp_args::mcp_text ( args, count, L"subtract" ), L"true" ), note ) <= 0 )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 64: {

			base::writer note;
			const wchar_t* op = mcp_args::mcp_text ( args, count, L"op" );
			double fallback = base::same_text ( op ? op : L"", L"weld" ) ? 0.01 : base::same_text ( op ? op : L"", L"inset" ) || base::same_text ( op ? op : L"", L"bevel" ) ? 0.25 : base::same_text ( op ? op : L"", L"mirror" ) ? 1.0 : 2.0;

			if ( model_geometry_op ( op, static_cast < float > ( mcp_args::mcp_number ( args, count, L"amount", fallback ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"depth", 1.0 ) ), note ) <= 0 )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 62:
		case 63: {

			base::writer note;

			if ( index == 62 )
				ok = model_decimate ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", -1.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"keep", 0.5 ) ), note );
			else
				ok = model_set_view ( mcp_args::mcp_text ( args, count, L"mode" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 58:
		case 59: {

			base::writer note;

			ok = index == 58 ? model_export_file ( mcp_args::mcp_text ( args, count, L"path" ), note ) : model_import_file ( mcp_args::mcp_text ( args, count, L"path" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 56:
		case 57: {

			const wchar_t* op = mcp_args::mcp_text ( args, count, L"op" );
			const wchar_t* path = mcp_args::mcp_text ( args, count, L"path" );
			base::writer note;

			if ( index == 57 )
				ok = model_ab_op ( op, note );
			else if ( base::same_text ( op, L"restore" ) )
				ok = model_restore ( path, note );
			else if ( base::same_text ( op, L"save" ) )
				ok = model_autosave ( path, note );
			else {

				ok = false;
				note.add ( L"Use save or restore." );

			}

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 38: {

			const wchar_t* op_text = mcp_args::mcp_text ( args, count, L"op" );
			const wchar_t* bone_text = mcp_args::mcp_text ( args, count, L"bone" );
			int32_t op = -1;

			for ( int32_t k = 0; k < 8 && op_text; k++ )
				if ( base::same_text ( op_text, weight_op_names [ k ] ) )
					op = k;

			if ( op < 0 ) {

				fail ( L"op must be add, subtract, set, smooth, normalize, mirror, auto or transfer." );

				break;

			}

			int32_t bone = bone_text && *bone_text ? model_bone_index ( bone_text ) : -1;

			if ( op <= 2 && bone < 0 ) {

				fail ( L"add, subtract and set need a bone name from model_bones." );

				break;

			}

			base::writer note;

			ok = model_weight_op ( op, bone, static_cast < float > ( mcp_args::mcp_number ( args, count, L"amount", 0.25 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) ), note ) > 0;

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 81: {

			base::writer note;

			ok = model_subdivide ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"levels", 1.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 82: {

			base::writer note;

			ok = model_sculpt ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", 0.0 ) ), mcp_args::mcp_text ( args, count, L"brush" ), mcp_args::mcp_text ( args, count, L"points" ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"radius", 1.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"strength", 0.5 ) ), mcp_args::mcp_text ( args, count, L"mirror" ), mcp_args::mcp_text ( args, count, L"delta" ), mcp_args::mcp_text ( args, count, L"subtract" ) && base::same_text ( mcp_args::mcp_text ( args, count, L"subtract" ), L"true" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		default: fail ( L"Unknown tool." ); break;

	}

	base::copy_text ( text.text ( ), out, room );

	return ok;

}