# Architecture and port boundaries

The product consists of `fta2-ce`, its own platform layer and the imported SAGA2 gameplay algorithms. The ScummVM development reference is built separately and is not linked into the product.

Large SAGA2 implementation units are divided by responsibility: `actor_*` separates
prototype actions, behavior and animation; `object_*` separates world loading,
sensors, iterators and presentation; `motion_*` separates commands, archives and
per-frame action families; `path_*` separates terrain/masks and nearby-site search;
`tile_*` separates active terrain, resources, platforms, picking and rendering.
Private implementation headers retain the shared state and type declarations.
The native `probe_*` files similarly separate deterministic integration scenarios
and share internal input drivers. These boundaries do not change simulation order
or the original serialized layouts.

Task persistence remains in `task.cpp`; `task_navigation.cpp`, `task_hunt.cpp` and
`task_band.cpp` contain navigation, target pursuit/combat and group/patrol tasks.
Their private header declares shared archive and repulsion helpers. Object slot
placement and stacking live in `object_inventory.cpp`. Container grid rendering
and input live in `container_view.cpp`, while `contain.cpp` owns windows and nodes.
`interface_indicators.cpp` contains reusable portrait, status, health, mana and
capacity controls; `intrface.cpp` wires the HUD and its callbacks. Localization
document/placard scenarios are separate from live Options/language-switch tests.
These source boundaries preserve task IDs, save layouts and frame update order.

`terrain_volume.{h,cpp}` shares tile-volume classification between direct world
queries and cached pathfinding queries. The query explicitly retains the direct
query's signed 16-bit height arithmetic, the cache's 32-bit height arithmetic,
their different raised-surface tolerances and the direct query's active-tile flag.
Surface selection, target insertion, nearby-cell expansion and motion archive
payloads retain their original ordering and tie rules. Modal language tests and
spell-drag tests own their scenario state and advance through explicit phases;
runtime checks group independent path, graphics, input and mixer fixtures.

Actor need evaluation, damage morale thresholds, sprite pose preparation and held
sprite components use explicit helpers. The renderer retains the original sprite
part order, viewport bounds and mouse-picking fallback order. Terrain support and
path backtracking reject irrelevant entries before descending into nested work.
The private HUD interface creates localized name plaques alongside the reusable
indicators; HUD setup still owns the original image resources. Map wheel-target
resolution is separate from focus/button dispatch. The widescreen probe keeps
shared fixture state in its private header and implements map/exploration checks
in `widescreen_map_probe.cpp`; Python validators enumerate independent matrix
dimensions in the same order through `itertools.product`.

UI event delivery separates wheel handling, hover-panel routing, button transitions
and accelerator activation. Container rendering separates slot backgrounds and ready
items. Follower sensing shares its ordered traversal, while inventory insertion
keeps equipment-use discovery and trial-drop mutation checks explicit. Pathfinding
separates neighbor terrain sweeps, stair direction checks and result backtracking;
walking independently selects its stair animation. Script execution separates
switch/random branch decoding and thread wake-up checks without changing the stack,
program counter, timer or RNG sequence. Matte rows, text-outline bits, shadows,
italics, dialogue bitmaps and native cursor composition retain their original
pixel and integer-width rules.

Metatile drawing and masking share edge resolution. Terrain line sweeps keep
fixed-width traversal state separate from opacity and diagnostic steps; path
initialization separates obstacle volumes and starting cells. Script arithmetic
uses explicit typed handlers, and common script bridges own sensing results,
bounded formatting, payments and speech creation. Spell targets share ordered
iterator/effect traversal. Motion actions share interaction completion, closest-TAI
geometry and walk animation steps; walk serialization remains in archive order.
Sidebar and live Options probes separate individual cases from their enumeration
through private fixture state without reducing scenario coverage.

The MIDI parser shares tracker advancement between timed playback and seeking,
while note expiration and emergency note-off emission retain their original order.
Nuked OPL3 uses explicit operator-register dispatch and four-operator routing
tables; envelope shift/increment helpers preserve integer conversions and sample
update order. Timed event processing and SysEx delay handling are separate steps;
OPL3 drum keys share one ordered update operation, and envelope timers advance
independently of tremolo/vibrato. Miles timbre selection retains file-over-stream
precedence and the original OPL3/AdLib fallback order. These are local adaptations
of the pinned imported algorithms.

SDL event translation lives in `runtime_input.cpp`. Panel event routing and
container drag/drop handling are separate from their drawing implementations.
Glyph rasterization, tile-surface picking, object sprite preparation and terrain
rays have their own implementation units. Shared line stepping, glyph runs and
visible-platform collection preserve the original integer widths and draw order.
Localized Options, widescreen modal and mental-sidebar scenarios use private
fixtures with the same case enumeration, assertions, counters and captures.
The mental-scroll scenario scopes each category's object/window references before
save restoration and separates navigation, input guards, ability interaction,
category switching and restoration checks. Miles circular voice allocation,
priority collection and gain/panning stages retain their original ordering and
integer-width conversions through explicit helpers.
Tile-run clipping and forward/backward pixel scrolling keep their original bounds,
copy directions and integer widths. Object-name lookup shares a typed array scan
so world records retain their derived-class stride. Damage notification, hover
intents, glyph advances, document collection and capture validation have explicit
helpers; capture matrices retain their distinct panel dimensions.

Script thread scheduling/persistence and actor-native script bridges are separate
from opcode decoding and global call tables. Actor goals and automatic carried
storage are separate from combat reactions. Object action bridges, inventory
prototypes, background simulation, motion terrain support, walk-step selection,
motion restoration, point-to-point path checks and spell collisions each retain
their existing shared state and serialization order. MIDI seek state, Miles
timbre loading and Nuked OPL3 envelopes have explicit private boundaries; imported
versions and licences remain pinned.

Opcode execution lives in `script_opcodes.cpp`, while `interp.cpp` retains
addressing, script resources and thread entry points. Object-native bridges and
their call tables live in `script_objects.cpp`; weapon prototypes and specific
spell effects have separate units. HUD callbacks, keyboard accelerators and
placards are separate from control setup and dialog management. Font construction
is isolated in `localization_font.cpp`. The inventory probe shares an explicit
fixture across physical-window checks and live Options scenarios, retaining its
case order, snapshots, counters and captures.

| Component | Responsibility |
|---|---|
| `src/main.cpp` | CLI, user paths, data validation and direct game startup |
| `src/platform/startup.*` | Bundled-data discovery, remembered installations and the Windows folder picker |
| `src/platform/resources.*` | SHA-256, HRES bounds checks, the supported DOS profile and deterministic extraction |
| `src/platform/runtime.*` | Standard containers and streams, files, configuration, timers, SDL window/input/palette and PCM mixing |
| `src/platform/saves.*` | Original chunk-format validation and optional native metadata |
| `src/platform/localization.*` | Embedded translation catalogs, presentation-only lookups, language preference and owned localized bitmap fonts |
| `src/saga2/` | Simulation, SAGA bytecode, original UI, inventory, dialogue, magic, combat, maps and software rendering |
| `src/audio/` | Portable XMIDI/Miles algorithms, the Nuked OPL3 chip and a small native MIDI interface |
| `src/platform/probe.*` | Development scenario enabled explicitly by `--smoke-test` |

The platform provides an indexed framebuffer: 640 × 480 by default, or 854 × 480 in the optional widescreen mode. The original renderer writes 8-bit pixels; SDL receives an RGBA texture after palette and cursor application. Nearest-neighbour filtering and letterboxing preserve the active framebuffer aspect ratio. Mouse coordinates use the same SDL logical presentation, including after window resizing and changes in pixel density. Normal simulation uses the original 72 Hz timer. Test mode uses controlled virtual time and seed 42.

The mixer owns the audio callback and converts original PCM data to floating-point stereo at 48 kHz. The XMIDI parser and Miles driver write to Nuked OPL3; music timing advances with generated audio samples. Speech channels retain their distance attenuation separately from the configured speech gain. Mixer synchronization updates that gain under the audio mutex, so an active stream reacts immediately without restarting and without applying the setting twice to new speech. The deterministic mixing hook returns its rendered stereo samples for gain regression checks. The base DOS profile has no usable speech and uses text fallback. Optional verified CD speech is enabled after startup validation; missing, silent or inaudible requests also retain the fallback. The driver uses the original instrument banks. The callback and game thread synchronize mixer/music state through mutexes. Audio does not require a system MIDI synthesizer or DOS drivers.

Saves are written outside the installation, first to a temporary file and then replaced through SDL. The header and all 30 original chunks are preserved, followed by an optional `NRNG` chunk containing a 4-byte little-endian seed. Original saves without this chunk can be loaded. Before destructive restoration, the loader checks the header, chunk bounds, duplicate tags and required chunks. This validation does not make the format a general-purpose secure parser for arbitrary untrusted input.

The infrastructure port replaces `Common::` names with `Native::` and removes inheritance from `Engine`, `OSystem`, the detector, metaengine, plugins and GUI debugger. Native streams and utilities are new implementations based on the standard library. Only selected portable gameplay and audio algorithms remain from ScummVM. The preserved random sequence matches `common/random.cpp` from the pinned revision.

New `MotionTask` instances are value-initialized to make saves reproducible. Cancelled tasks are released after the game step finishes; cancelled pathfinding must not dereference a destroyed owner. The port also fixes resource ownership issues found by sanitizers and handles an empty window list.

The gameplay G shortcut searches only the selected actor's inventory through the original recursive container iterator. For the supported DOS profile, map prototype 320 uses ordinary Inventory class 13 and on-use script 1149; the shortcut schedules `MotionTask::useObject` just like inventory double-click. Original scripts continue to decide whether and where to show the map. Modal input, UI locks and held/dragged objects prevent shortcut activation.

The map modal alone handles arrow-key panning. Screen-horizontal movement changes its two isometric base coordinates in opposite directions; screen-vertical movement changes both together. Each key advances two metatiles per axis, using the existing draw-time world bounds. SDL key repeats continue the movement. Legacy Home/End/Page Up/Page Down, map scripts, party position and shared exploration remain unchanged. Special key codes bypass character case conversion in the UI dispatcher.

## Localization and captured speech

The language modal offers four mutually exclusive radio choices in two rows, with E/C/S/F shortcuts and unchanged confirmation bounds. Per-language font copies preserve explicitly bound endonyms and captured speech; original fonts remain available. NLOC version 1 retains its layout and uses the existing language byte: 1 Czech, 2 Spanish, 3 French. Loading a save never changes the user preference.

The platform localization service accepts native UI literals, original NAME indices and original script segment/table/index keys through separate interfaces. UTF-8 catalogs under `localization/` are compiled to an embedded sorted, language-qualified table (Windows-1250 for Czech, Windows-1252 for Spanish/French) using Python's standard library. Each game entry is checked against the SHA-256 of the exact original bytes. Missing or stale entries return the original and emit a bounded English diagnostic. Preserved entries reference the user's original data instead of embedding original strings. The interpreter's `strAddress`, object lookup by name, resource identifiers and technical logs retain the original strings. Translation is applied only at display formatting boundaries, including `%n` names and `%s` script strings; formatting arguments and choice/image/page markers retain their order.

`language=en|cs|es|fr` belongs to the user configuration. Options has a Language button at (214,206), below the game clock checkbox; its independent modal commits an accepted selection immediately after destroying the Language window, while Options stays open. Options owns caption refresh bindings with copies of source literals and original fonts; Apply updates them in place without rebuilding controls or resetting sliders. The shared localized-interface refresh updates status messages, tooltips, names and owner markers. Closing Options discards the pre-switch saved framebuffer and redraws instead of restoring old-language pixels. The other Options preferences also apply without closing the window. Entering any translated language enables subtitles, while later user changes to that preference remain available. Control labels, actor state text, hovered/held-item text, owner initials and name plaques are refreshed through the normal redraw path. Speech assembled before a switch retains its captured language. English CD voice identifiers and decoding never depend on translated text.

Localized fonts are owned memory copies of the original bitmap fonts, with Czech Windows-1250 or Western Windows-1252 glyph recipes appended to their pixel data and metrics. Original English fonts and source resources remain available. Cached font copies are released before executable resources. Rendering indexes glyph metrics using unsigned bytes. Fixed controls check actual glyph widths and outlined/shadow ink height at the original font size. Speech checks its assembled block including choices, and documents check buffers, page/line capacities and actual rendered lines. Overflow increments a diagnostic counter; localization integration requires zero. Runtime checks and extracted catalog coverage do not prove that every story branch has been exercised or linguistically reviewed.

Portrait names are embedded artwork rather than font text. Czech Julián/Filip plaques compose the original bold letter pixels from BTN 8/9 in memory, with an acute accent and F derived from the original strokes, retaining the foreground/shadow palette. Clear textured edge pixels cover the entire old lettering and shadow; English/Spanish/French and the Czech Kevin plaque keep the original images. No recovered glyph or background assets are shipped. Credits are generated by script 110 using table `script:86:2:*`; role fragments are localized while author names, company/game titles and licensing text are retained. Localization integration explicitly includes this script and captures all its page spreads in all four languages and every aspect/sidebar combination.

Original speech text and its timing remain in the unchanged `SPCH` chunk. When translated speech is pending, an optional `NLOC` chunk after the original chunks captures its display text. All fields are little endian: `u16 version=1`, `u16 record_count`, then records with `u16 speech_ordinal`, `u8 language` (1 Czech, 2 Spanish, 3 French), `u8 reserved=0`, 64 ASCII hex bytes of SHA-256 over the canonical speech bytes, `u16 display_length`, and that many bytes in the captured language's encoding without a terminator. Ordinals match `SPCH`: active list followed by inactive list. The validator checks chunk bounds, ordinals, duplicates, hashes, choice counts, NUL absence and an 8,192-byte display limit before destructive restoration. Canonical speech retains its original 512-byte capacity. Saves without `NLOC` restore pending speech in English. The loader continues beyond `CONT` to read optional native chunks, skipping unknown chunks; neither `NLOC` nor `NRNG` changes the global language preference. Captured speech images are released during cleanup/load as well as normal disposal.

See [catalog workflow, draft status and translation provenance](../localization/README.md). Complete localization release acceptance requires reviewed display text, all relevant layout checks and linguistic/visual review; draft entries deliberately fail the catalog completeness audit.

## Optional original CD speech

`--voice-file PATH` explicitly selects an optional English CD `FTAVOICE.HRS`. Otherwise startup checks `media/FTAVOICE.HRS` beside the data directory, followed by the data directory itself. The 15,042-byte fake DOS archive is ignored. The real archive is pinned by size and SHA-256 after HRES bounds validation; it contains one TALK group with 4,320 mono signed little-endian 16-bit Shorten v1 recordings at 22,050 Hz. All five shared CD archives are identical to the supported DOS profile; no Windows executable or executable offsets are used. The voice archive is opened read-only and is not extracted into the user's resource cache.

The native adaptation bounds Shorten reads, Rice widths, predictor dimensions, PCM growth and block changes, preserving unshifted predictor history across blocks. EOF and unsupported inputs return failure instead of looping or leaking. Shift 32 represents a zero block. The decoder retains signed/unsigned 8/16-bit PCM and up to two interleaved channels; the native mixer preserves stereo channels and frame duration. Every actual recording matches the pinned imported decoder's PCM exactly. The final I194 recording starts beyond 256 MiB, requiring the HRES offset mask to preserve bits 28–30 while retaining bit 31 as the external-resource flag.

Voice requests decode every segment before acceptance. A temporary owned queue commits only after all segments succeed, so missing or undecodable segments cannot suppress text or leave partial utterances queued. The mixer owns each active PCM stream; abort clears both active playback and pending segments. Current speech identifiers are initialized and cleared on completion. Saved voice flags are revalidated before speech layout, and the sample array reserves its terminating zero without changing serialization. Subtitles and dialogue choices follow the original voiced/unvoiced rules. Zero speech volume, mute, missing voices and inaudible distance return failure for text fallback; the mixer applies live speech gain once, independently of distance and SFX/music. Startup clears the hidden forced mute persisted by older unvoiced releases. Simulation timing, RNG, world rules and save chunks are unchanged.

`tools/package_complete.py` includes the verified local, user-requested voice archive in the single complete Windows ZIP. The legacy `tools/package_voices.py` remains available for older releases. Source and public engine packages exclude original media. The media manifest records the original audio's hash and copyright scope; the engine never downloads media itself.

## Display layout and live widescreen switching

`DisplayMode` and `DisplayLayout` define the classic and wide layouts independently of physical window dimensions. Widescreen adds 214 logical pixels to the map width, retains the 480-pixel screen height and moves the original sidebar right by 214 pixels. Frame artwork repeats a 32-pixel section over the new map space while retaining the original corners and sidebar ends. Compressed buttons share the inherited panel rectangle for hit testing, drawing, invalidation and cursor restoration; no button subclass retains a separate copy. Both sidebar control panels, indicators and hit regions move together; the status line expands with the map. The camera preserves its world-space center, and rendering, speech placement, cursor text and map input use the active dimensions. The original display-object limit is 100 in classic mode and 150 in wide mode; simulation activation distances remain unchanged.

The `widescreen` preference lives in the user configuration and defaults to false. Options queues the requested transition from its checkbox callback. The game thread applies it after input dispatch returns, including when Options is the current modal. Nested Language, Save/Load, Credits and other dialogs still block layout transitions. Options is recentered and its decorations follow the new origin; child controls remain alive at the same local coordinates. Its obsolete saved background is discarded before subsequent redraws and closing Options repaints the game. Screen and map buffers and the SDL texture are allocated before committing; allocation or SDL failure keeps the working mode and restores the preference. The SDL window, fullscreen state, world and existing controls survive the transition. Floating windows retain their coordinates unless they must be clamped inside a smaller framebuffer. All window clips and cursor input are refreshed. Saved screen backgrounds carry dimensions and cannot be restored into a differently sized framebuffer.

Window closing sends a pointer-leave event before removing the hovered control or its focus references. This runs while the control is alive, clears visible hover text and resets the inventory hover cache so the delayed object-text timer cannot revive a closed window's tooltip. It applies to keyboard and mouse closure through the shared window lifecycle. A refused close during dragging leaves hover and focus intact.

Physical container windows have a 25 × 21 carrier control at local (119,66), beneath the original container icon. It is independent of `alternate_sidebar` and display mode. Each regular container-window update resolves `GameObject::possessor()` through nested inventory parents and maps player actors to Julian, Phillip or Kevin. The saved `ContainerNode` owner remains the original window association and is never rewritten for this display. Only a changed carrier invalidates the control; composition restores its decoration when possession becomes neutral. A stationary hover also receives the changed English carrier tooltip. The hit rectangle matches drawing and invalidation, and clicks do not capture input. Ground and non-player containers have no marker or hover target; death containers remain unchanged. Mental windows reuse the diamond control at local (76,42), overlaying the lower-right corner of the original head illustration above the item grid. They resolve the actor from `ContainerNode::getObject()`, independently of the selected brother or active category. Their passive tooltip reads "Julian's abilities", "Phillip's abilities" or "Kevin's abilities". The marker is drawn after the head button and takes hover priority within its rectangle. Category regions elsewhere, close/scroll controls, window size and grid geometry are retained. Closing or hiding uses the same pointer-leave cleanup.

The enlarged diamond uses the existing indexed palette: ruby 132/131/129, sapphire 178/175/172 and amber 92/90/89, with gold/brown bezel colors 89/67/48. Its faceted inset and dark outline retain the original jewel design, enlarged to end immediately above the inventory view. The original ThinFix8 font displays a pale J/P/K initial in color 34 with brown shading. The full diamond and its text render into one clean 25 × 21 indexed stamp, presented with a matte blit. This avoids inherited inventory-quantity outline styles and direct `setPixel` writes that do not present through `gDisplayPort`. Normal opening and partial redraws use the same complete stamp. The initial sits below oversized container sprites; integration checks every white glyph pixel. Actual sprite bounds replace the old fixed 36 × 36 container-image bounds so partial neighboring invalidations restore large original icons correctly. Original nontransparent sprite pixels are retained where a large icon reaches the badge's top edge; the temporary clip is restored after this composition. No game objects, configuration fields or save metadata are created.

Mental inventory windows open at (478,114), 158 × 215 in classic mode and (692,114) in widescreen, retaining their original inset over the right sidebar. When constructing a mental window, the original complete default rectangles from either display mode are recognized and translated to the active sidebar. This also handles stored defaults from older saves and hidden windows; other remembered or dragged rectangles are retained. Visible windows retain the existing display-transition and clamping rules. No save metadata or configuration is added.

Modal windows retain their artwork dimensions and vertical position. In wide mode they center horizontally on the whole screen when opened. Saves do not store the display preference; original saves and saves made in either mode load into the currently selected layout.

## Document page composition

Document composition passes a screen-coordinate clip to the decorated-window renderer, together with the screen-to-local offset for its temporary pixel map. A local clip can miss centered scroll/parchment decorations in widescreen and leave transparent pixels where the previous text must be erased. Each page redraw therefore reconstructs the original artwork before drawing text and images. The original-data localization probe compares forward and reverse navigation with a full independent window repaint, including wheel routing and page limits in both languages, aspect ratios and sidebar layouts.

## Inventory wheel input and game-time HUD

Wheel events retain the platform's existing logical coordinate and flipped-direction translation. The UI dispatcher resolves the frontmost window under the event position, routes only its physical or mental inventory grid and blocks underlying windows during a modal dialog. Existing vertical-document handling is retained. Button/drag state and the quantity selector block inventory wheel input without changing focus, except an active spell reorder may scroll its own frontmost grid. Each view owns a fractional remainder, cleared on leaving or hiding; whole steps clamp to the original row limits. A changed position invalidates the grid and refreshes its stationary object-hover cache. Holding an item without a pressed button remains supported.

Physical and mental empty slots use absolute row-major numbering from 1, drawn in ThinFix8 with muted warm-gray palette color 37 and a thin dark outline in color 24 for readability against the textured backgrounds. A clean transparent stamp isolates number drawing from quantity-text styles. Existing object lookup determines occupancy, so invisible backing stacks and enchantments do not acquire new interaction behavior. A shared internal eligibility check governs wheel routing, scrolling and placeholders; death and fixed ready views retain their original rendering and input. Mental windows keep four visible rows out of twenty, with four columns and absolute numbers 1–80. Changing the actual category container resets the row and fractional remainder through the common container setter used by header controls, sidebar controls and keyboard shortcuts. A stationary hovered grid refreshes its object text after the switch. Choosing the same category retains the position. The scroll state remains transient, without new save metadata.

Spells alone support left-button drag reordering. A single press with an empty cursor previews the existing original object; movement of four logical pixels in either axis begins a reorder. Until release, the object's parent and slot remain unchanged. A plain click runs the original take action on release, preserving click-to-use and double-click behavior. Releasing in the same frontmost spell grid changes only the original objects' row/column coordinates, swapping an occupied destination while preserving their other fields. No alias, insertion script, spell action, RNG draw or mana expenditure is involved. Existing object save fields retain the order without new metadata. Release outside the grid cancels, including over the map; normal click-to-use still reaches the original world handler. Source identity, slot, category and owning brother are revalidated before committing. Closing, hiding, category/brother/display changes, save/load and an SDL focus-loss event discard the pending gesture. Wheel routing permits only the captured spell view during that drag, retaining existing modal, overlap, right-button and quantity-selector blocking. Partial redraw and hover refresh use the same current grid coordinates.

Physical reordering remains a two-click drop operation. After the existing cursor replacement, the container view resolves the object's actual parent and absolute source coordinates. The swap path accepts only a frontmost, accessible physical grid in the same container, with the whole source quantity selected and no other physical object in the source slot. Merge/stack compatibility and a container destination retain the original motion/action path; failed nested insertion does not fall back to swapping. An eligible swap changes only `u/v` of the source and every member of the destination stack, preserving each member's `z`, identity, parent and quantity. Existing image invalidation refreshes other views, and the current view refreshes stationary hover information. Same-slot drops are no-ops. Mental, death and ready inventories, cross-container transfers and use actions retain their existing dispatch. No objects, save fields, configuration or simulation steps are added by a swap.


`show_game_time` defaults to false. Night occupies the left-column bottom row at (14,206), below Speech Text, while the right column starts at the same height as Auto-Aggression: Widescreen at (214,137), New layout at (214,160), and Show game time at (214,183). All use the original 18 × 17 checkbox bounds in both Options variants, without resizing the dialog. The obsolete bottom text-fallback notice is omitted; fallback behavior is unchanged. The requested configuration applies through the shared presentation update after checkbox dispatch, while Options stays open. It is saved normally when Options closes. The engine reads the same preference at startup. The HUD formats the existing calendar as `Day N HH:MM`, with day = `_days + 1` and minute = `_frameInHour * 60 / kFramesPerHour`; it never advances the calendar. A transparent original-font stamp sits eight pixels inside the map's top-left corner, below floating windows and without hit regions. A fixed-size clean-world background captured during normal rendering restores the clock region on partial window redraws, avoiding old window pixels and digit remnants. Configuration remains outside game saves; inventory capacity, simulation, timing and RNG are unchanged.

Options and Hot Keys use the same 47-pixel title text area as Save/Load and message dialogs, retaining the original header artwork and font. Hot Keys is 487 × 336, with 13-pixel shortcut rows and a 121 × 30 Close control centered on the visible plaque at (179,292), leaving 14 pixels below it inside the window. Options keeps its existing size, position and controls.

Night uses the existing palette calculation with an immediate transition in Options; other modals retain their paused palette behavior. Volume, aggression, weapon and subtitle callbacks keep their existing immediate state changes. Only save/load/new-game actions remain deferred until dialog cleanup, as required by their world ownership. The palette preview does not invoke ambient-music selection. Checkbox label rectangles use the available column space, including the outline, without changing font size or the Options frame.

## Optional sidebar layout

`alternate_sidebar` defaults to false and lives only in the user configuration. The **New layout** checkbox uses the spare right-column row below Widescreen in both Options variants. After checkbox dispatch, the shared display update applies this preference while Options remains open, even when the framebuffer dimensions stay the same. No SDL framebuffer replacement is needed for a sidebar-only change.

The six controls beside each portrait form a 28 × 27 grid with five-pixel gaps: columns at x=559 and 592, rows at y=22, 54 and 86. Group rows add 150 pixels per brother, and both panels receive the normal widescreen sidebar offset. The mental control scales its original 44 × 43 image with nearest-neighbour sampling while retaining its three horizontal Ideas/Spells/Skills regions and explicit owning-brother identifier. Group clicks select that brother through the original selection path and invoke his original mental-container action without changing panel mode. HP first composites the original star at (1,1) and frame at (0,0) in a 33 × 33 temporary image, then scales to its single 28 × 27 drawing, hit, invalidation and cursor-restoration rectangle. Separate original frame controls are disabled in this layout. Center On and banding move from y=56 to 54; portraits and inventory rows retain their coordinates. Disabling the option restores the original HP size, frame and middle-row positions; added group mental controls are disabled and reject hit tests.

The gold control at (486,265), 45 × 43, displays the original Gold Coin inventory sprite above the exact total for the displayed brother. Its owned background retains the full circular bezel and gold corners from the left half of original CONT/GJB0 (88 × 43). The first and last pale pixels (palette index 34) in each row delimit the original interior; only those spans are replaced, removing the embedded balance symbol while preserving the complete medallion. Bronze palette colors 48, 49 and 50 shade the inset from top to bottom. Digits use light gold color 89 with shading from colors 67 and 48. The prototype's palette translation is applied without creating game objects; the sprite fits proportionally within 25 × 12 pixels at (9,9) using nearest-neighbour downscaling only when needed, including at a zero balance. The number occupies 23 × 14 pixels at (10,20); long totals are fitted to that width using a temporary buffer sized to the actual text. Its 45-pixel cell directly adjoins the original 88 × 43 weight/volume field at (531,265), forming a 133 × 43 strip with medallion centers 45 pixels apart. The gold background includes the original internal joint column. The ready-panel weight/volume background replaces only its first eight columns with columns 45–52 of the same original image, repeating the internal joint instead of an outer border. Weight/volume pies, symbols, hit regions and all container-window frames retain their original geometry and artwork. Disabling New layout uses the unmodified background. The counter uses the original recursive inventory iterator and sums Gold Coin stack quantities, including nested closed bags. It does not execute scripts, consume RNG or count other brothers' possessions or jewellery. It refreshes when the total changes and during panel redraws. Its full 45 × 43 rectangle handles hover events in individual New layout only; clicks have no action. The original cursor-text system shows Gold followed by the exact amount, clears it on leave and polls while hovered. Inventory changes also refresh a stationary tooltip immediately through the existing mouse-panel query. Disabling New layout restores the original mental control hit region, and group view never receives gold hover input.

Ready-container construction and layout both apply the active horizontal offset. This also corrects the earlier displacement after loading a save in widescreen. Changing the option does not change the save format, simulation, exploration or currency rules. The original layout remains the default.

## Complete packages and startup

The SDL window starts in borderless desktop fullscreen, covering the monitor without changing its display resolution. The title bar and Windows taskbar are covered. Alt+Enter uses SDL fullscreen transitions to switch to a resizable window and back, preserving manually selected windowed sizes, maximization and position for the session. Automatic client dimensions follow the active framebuffer (640 × 480 or 854 × 480); changes apply immediately while windowed or after leaving fullscreen. Before a mode change or entering fullscreen, the platform compares the settled windowed size with the last accepted automatic size. Fullscreen monitor dimensions never count as a manual resize. SDL synchronization accounts for asynchronous window transitions, and the accepted automatic dimensions account for desktop constraints. Mouse conversion is refreshed after size and fullscreen changes. No additional configuration is stored. Both Enter keys and both Alt keys work. The platform consumes the shortcut before delivering keyboard events to the game UI, and key-repeat events do not toggle the window again. Rendering remains letterboxed at the selected aspect ratio with nearest-neighbour sampling; mouse conversion continues through the same SDL logical presentation after either transition.

Explicit `--data-dir` takes precedence. Otherwise the engine first checks `data/` beside the executable and then beside its containing directory, supporting both a flat layout and `bin/` plus sibling `data/`. An existing bundled path is authoritative even if incomplete or damaged: normal profile validation reports the failure rather than silently using a remembered installation. Only when no bundled path exists does discovery check the saved path and legacy locations, with the Windows folder picker as a final interactive fallback.

`tools/package_complete.py` combines a desktop engine ZIP with exactly eight allowlisted files from the supported DOS profile. It verifies their baseline SHA-256 hashes before writing, produces a deterministic ZIP for identical inputs and records data provenance in `bin/package.json`. It does not execute or modify the original files. Complete GitHub releases also include the verified voice archive under `media/` and the matching data-free source ZIP under `source/`. Desktop CI uses `tools/package_release.py` to embed sources into engine-only artifacts. After all builds pass, the publication job downloads the pinned input through `tools/release_data.py` and assembles all three complete ZIPs through `tools/release.py complete`. Missing or invalid inputs block publication. CPack engine/source ZIPs remain internal build intermediates. Source archive roots must match the runtime version; unsafe entries and game/development data in sources are rejected before creating output. Packaging tools refuse existing output ZIPs.

## Definitive Edition

The first version preserves the original mechanics and runs scripts from the original `SCRIPTS.HRS`. It does not recover the authors' story-script source files. A script disassembler, assembler and editor belong to a later stage.

Original resource loading, simulation and presentation have separate source areas and platform interfaces. SAGA2 still contains its original global state and coupling between gameplay UI and simulation. New UI, replacement graphics and further DE changes should follow completion of the regression scenarios and a full playthrough, with interfaces introduced gradually around these areas.

Exploration remains the original per-world `AMAP` visited-bit array, shared by all brothers. `updateMainDisplay` marks a radius of two metatiles around the tracked actor and skips the four corners of the clamped rectangle. Viewport dimensions do not enter this rule. The widescreen development probe checkpoints the world, tests separated brother positions and metatile-boundary crossings in both modes, checks a second world and restores all brother positions/worlds, visited bits and RNG. Ground-plane coverage samples normalize the camera to its settled actor-centered position; they do not claim coverage during camera panning, terrain occlusion or elevated viewpoints.


## Persistent diagnostics

`src/platform/diagnostics.*` owns one process session outside the engine lifetime, so the audio callback and engine destructors finish before diagnostics close. Logs live under the selected user/save directory, never inside game data. Routine messages use a mutex, bounded formatting and an unbuffered file; SDL output is mirrored while preserving the original console callback. Input records omit mouse motion. World context is copied into lock-free atomics each event loop, with a routine snapshot at most once per five real seconds. Logging does not read or advance simulation time or RNG.

Fatal records use fixed storage and a preopened OS file handle, avoiding stream locks and allocation. POSIX fault signals restore and re-raise the previous disposition after the record; sanitizer builds retain ASan's own signal handlers. Windows uses `SetUnhandledExceptionFilter` and a precreated worker thread for the system DbgHelp `MiniDumpWriteDump` call with captured exception information and a ten-second wait limit. Clean shutdown restores callbacks and handlers, joins the waiting worker and releases handles. Caught startup errors also persist their reason; failures before the selected directory is usable fall back to SDL's default user directory. If logging itself fails, the original error and working game remain available.

There is no promise of capture after forced process termination, storage failure or severe process corruption. Logs contain local paths and actions and are only shared manually. At startup, matching session logs are pruned to nine older files and dumps to three older files. The current routine log is capped at 8 MiB, allowing one final limit marker and uncapped fatal records. Dumps are created only for a crash and are outside the routine-log cap.

Version 0.1.34 also makes motion retirement idempotent while a task awaits deferred deletion. `Actor::die()` can retire the death motion during its original script callback; the animation dispatcher then tries to retire it again. The second call now returns before touching the owner, consuming RNG, waking a thread or enqueueing a second deletion. The first removal retains its original behavior and save representation.


Automatic overflow storage belongs to the receiving actor's physical drop action. Original receive scripts and the main inventory have priority; only a shortage of ready slots enables traversal, only for living player brothers. An internal breadth-first search orders physical children by row, column and object ID, revalidates the recipient/ancestor chain before each attempt and excludes locked branches and the incoming container's subtree. Trials use original merging or a drop to an explicit slot, avoiding the generic insertion fallback through parents. A failed trial continues only if the source prototype, movement and object data are unchanged, ignoring native sibling relinking. Script changes stop routing. Overflowing merged quantities use an empty slot instead of the original truncating merge. Successful moves retain existing object/UI invalidation and save fields. Exhaustion uses the original ground-drop behavior and RNG; traversal itself makes no RNG calls. NPCs, dead actors, explicit inventory-slot drops and use actions keep their original paths.

## Player screenshots and Windows launcher

Print Screen is consumed in platform event polling before game keyboard dispatch, including in nested dialogs. Repeated key-downs are ignored. `platform/screenshots.*` writes the last presented RGBA image through SDL 3.4.18 PNG support: native framebuffer dimensions, current palette, cursor and tooltip, without desktop scaling or letterboxing. A typed result event queues a localized status message after capture; English diagnostics record the actual path and error. Test/reference PPM capture still reads the original indexed framebuffer and retains its previous bytes.

The preferred screenshot directory is executable-relative: above `bin/` in runtime packages, otherwise beside the executable. The selected user/save directory is the fallback. Canonical output checks reject game-data descendants before creating directories, and exclusive file creation prevents overwrites even across processes. Failed encodes or closes remove their partial file. Source packaging excludes screenshots.

Windows packages install a small GUI launcher named `Faery Tale Adventure II.exe` at their root, embedding the existing icon. It derives the engine path from its own Unicode module filename, forwards command-line arguments without changing their quoting, and starts `bin/fta2-ce.exe` without a console. The launcher waits for the child and returns its exit code; it does not load SDL or original data itself. Native Windows relocation, icon and argument-forwarding checks are required before release. A root EXE was selected after a relative Shell Link failed to display the game icon reliably before first launch.

## Player package contents

Manual release requests resolve the selected CMake version or an explicit tag to
one commit before building. Existing tags select their original source commit;
missing matching tags are created only after all platform builds and package
audits pass. The reusable desktop workflow accepts that source commit, and the
publication job checks out the same commit. Branch pushes retain ordinary CI;
tag pushes additionally start automatic publication. GitHub releases remain
development-alpha prereleases and include the explicitly requested verified game
data and English voices. Source archives and desktop CI artifacts remain data-free.

Runtime installation uses a common `bin/`, `licenses/`, `source/` layout, with shared SDL libraries under `lib/` on Linux/macOS. Each platform installs one root launcher and `START-HERE.txt`. Unix launchers resolve their own directory, quote paths and forward arguments with `exec`; they do not depend on the caller's working directory. `tools/package_release.py` validates an explicit player-file allowlist before adding the source ZIP. Loose desktop icons, headers, static/debug libraries, development executables and documentation are rejected. CMake no longer installs developer README/AGENTS files, docs, localization workflow, research records, complete third-party development history or loose Windows icon copies. These remain in the matching data-free source ZIP. Complete desktop releases add exactly eight verified DOS inputs under `data/`, one verified English archive under `media/`, the source ZIP under `source/`, and `START-HERE.txt`. `bin/package.json` consolidates file/source/voice hashes and original-data copyright notices; redundant voice and source README manifests are omitted. Unix executable modes and safe SDL library links are retained. Existing release packages are preserved; correcting an engine-only release requires archiving its original assets first.


## Community Edition identity and About

The executable and package identifier is `fta2-ce`. Window titles, CLI help/version and player notices use **Faery Tale Adventure II: Community Edition**. Earlier release archives keep their original names; historical evidence retains its original contents. The old profile identifier remains only as a migration lookup: the first default-profile launch copies regular `fta2.NNN` saves and then `config.ini`, skips existing files and links, rejects game-data descendants and leaves the old profile intact. Extracted resources are regenerated rather than copied. Explicit save directories do not migrate.

A palette-drawn 13-pixel information circle sits at the right end of the map status strip in both aspects and sidebar panels. The status text extent reserves its space. Its localized tooltip opens an independent decorated modal showing the product name, Community Edition, Dominik Hladík (2026), `FTA2_VERSION` from CMake and development-alpha status. Close, Enter and Escape restore the parent. Existing game fonts and decorations are reused; the author name explicitly binds the accented bitmap font in English too. The integration matrix exercises all four languages, both aspects, sidebar layouts and individual/group panels. Reference comparison remains strict unless `--allow-about-icon` is explicitly supplied; that option permits differences only inside the exact new circle, while comparing all simulation checkpoints and original save chunks normally.
