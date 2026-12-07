# Particle Editor verification

What checks each part of the editor. Self-tests run under `--self-test` (suites `particles` and `assets`). Gates run against the Counter-Strike 2 `pak01_dir.vpk`: all 2,490 particle systems once the full archive is on disk (the first pass had 386 local systems). Captures are the scripts in [captures](captures), run at 1100x720 and 1920x1080 in dark and light themes.

## Gates (Windows and Linux)

| Gate | Result |
| --- | --- |
| `--particle-edit-all` | 2490 of 2490 systems opened, edited, given a new child, previewed with a moving control point and the timeline, saved as `.vpcf` and `.vpcf_c`, and reloaded identically from both |
| `--particle-roundtrip` | 2490 identical after round trip, clone, `.vpcf_c` reload and `.vpcf` reload |
| `--particle-survey` | 0 failed; all 35,652 module uses in 179 classes simulated; 2,139 systems make particles alone |
| `--weapons-test` (VPK Browser) | 71 of 71 weapon models, 1,456 of 1,456 skins |
| `--particle-edit docs/particles/edit-full.txt` | 12 of 12 checks |

## By section

| Section | Self-tests | Captures |
| --- | --- | --- |
| 1 Document | an opened system writes back exactly as it was read; dragging one field merges into a single undo step; adding, moving, duplicating and removing modules each make one history step; undoing every step restores the opened system exactly; redoing every step restores the edited system exactly; jumping in the history list lands on that exact state; a new edit after undo drops the redo steps; adding a child system counts as a structural change; editing a field is not a structural change | save-reload, fork-save-reload |
| 2 Schema and library | the particle schema parses classes, uses and fields; module classes get friendly names and categories; help comes from the help table, with a fallback for the rest; enum options, ranges and labels are read; schema defaults write each field type with the right KV3 kind and value; float inputs show only the fields their type and map type use. [classes.md](classes.md) lists all 179 classes with typed parameters | templates-checks-ab (library), tab-fields |
| 3 Effect tree | moving a module up swaps it with the one above; duplicating puts the copy right after the module; disabling a module writes m_bDisableOperator; a module copied in one system pastes into another; deleting the only reference to a child system removes it, and undo brings it back; solo hides every other system; muting a module stops it in the preview without editing the effect | tree-operations (paste, solo, checks), child-delay |
| 4 Import game particles | the contents index is cached on disk and ignored once the archive changes; merging flags two emitter sets, stacked renderers and different max particles | import-browser (browser, contents, linked, forked, fork-linked, fork-saved), fork-merge |
| 5 Inspector | number fields evaluate typed sums and reject broken ones; a changed field shows as changed and resets in place; curve keys are written in the game layout and smoothed as splines; a straight curve evaluates to its input; gradient stops stay in order; the eyedropper writes a picked particle colour; the viewport gizmo moves an offset vector and linked parts scale together; a particle input remaps age into its output range | inspector (colour picker with HSV square and hex, curve, gradient), advanced-fold, texture-picker, vector-gizmo, presets-eyedropper, tab-fields |
| 6 Viewport | moving control point 0 moves where particles spawn; an orbiting control point moves and still replays the same particles; control point orientations are set and aimed | viewport, overlays (velocity, bounds, age, ids, module highlight, clicked particle attributes), control-points (muzzle flash glow from its light renderer), model-particles, stand-in, end-cap-and-cost |
| 7 Timeline | seeking and frame stepping replay the same particles every time; dragging a child's start writes m_flDelay, moves its lane, and undoes | timeline (loop range, 0.25x speed, onion skin), child-delay |
| 8 Simulation | the module tests in the assets suite (emitters, pre-emission, children from killed parents, per-child control points, expressions, paths, noise, orientations, renderers); stopping the effect runs end-cap decay; plane cull | end-cap-and-cost (per-module cost) |
| 9 Saving | a new compiled resource holds the KV3 in its DATA block; the LZ4 compressor output decompresses to the input; reals print in their shortest exact form; the deflate writer round-trips; H.264 exp-Golomb codes; the MP4 writer writes every box a player needs | save-reload, fork-save-reload, export |
| 10 Templates and usability | every template makes live particles within 1.5 seconds; the explosion template has four systems and A/B swaps the preview; a module saved as a user preset round-trips through KV3 text | templates-checks-ab (start page, checks, shortcuts, A/B), presets-eyedropper, warning-jump, panes |
| 11 Tests | all of the above, plus noise stays in range, repeats for the same point and time, and varies across space; the MCP tools create, edit, simulate and undo an effect | every script in [captures](captures) |