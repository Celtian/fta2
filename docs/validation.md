# Community Edition alpha 0.0.1 validation status

The result is a standalone C++20 engine using SDL 3.4.18. It was built and run on Linux and the actual Windows host with the original DOS data, without DOSBox or the ScummVM framework. **This is a development alpha; a complete playthrough of the port has not yet been demonstrated.** Version 0.1.33 aligns the Options right column, removes the obsolete fallback notice and consolidates each release into one ZIP with embedded corresponding sources; local Windows releases also include verified English voices. Version 0.1.32 enables separately verified original English CD voices while retaining the supported DOS profile and unvoiced fallback. Version 0.1.31 moves Night below Speech Text in Options and fixes live speech-channel volume synchronization. Version 0.1.30 tones down empty-slot numbers to muted warm gray while retaining the thin dark outline for readability. Version 0.1.29 improves empty-slot number contrast with pale digits and a thin dark outline. Version 0.1.28 adds physical-container wheel scrolling, subtle empty-slot numbers and an optional saved game-time HUD. Version 0.1.27 adds the same J/P/K diamond to mental inventories, identifying the window's actor independently of selection. Version 0.1.26 restores the diamond carrier marker in a larger size with J/P/K initials. Version 0.1.25 makes the container-carrier marker more visible with a broad colored J/P/K plaque and original-font initials. Version 0.1.24 identifies the actual carrier of open physical containers with an original-palette gemstone and English hover tooltip, independently of sidebar layout. Version 0.1.23 clears visible and delayed inventory hover text when closing windows with Escape. Version 0.1.22 joins the optional gold, weight and volume medallions into one continuous decorative strip. Version 0.1.21 anchors default Ideas/Spells/Skills windows to the active sidebar while preserving remembered custom positions. Version 0.1.20 gives the coin counter the complete original circular gold bezel, a bronze interior, light gold digits and an exact live hover tooltip. Version 0.1.19 aligns the optional sidebar controls to a uniform grid, scales the composite HP artwork and gives the coin counter original gold decoration. Version 0.1.18 adds coin artwork and per-brother mental controls in group view under New layout. Version 0.1.17 adds an optional individual sidebar layout with mental controls beside HP and a carried-gold counter. It also fixes ready-inventory positioning after loading in widescreen. Version 0.1.16 fixes immediate selected-state redraws of compressed sidebar buttons in widescreen. Version 0.1.15 makes automatic window sizes follow the active display mode and adds isolated per-brother exploration verification without changing the original reveal rules. Version 0.1.14 aligns Widescreen below Night and restores the original checkbox dimensions and compact Options height. Version 0.1.13 adds optional widescreen rendering with a wider map and the original sidebar size. Version 0.1.12 adds G/Shift+G to use the selected brother's carried map through its original script, including maps in closed or nested bags. Version 0.1.11 makes Escape close the frontmost container before opening Options. Version 0.1.10 adds mouse-wheel page navigation to vertical scrolls and parchment. Version 0.1.9 fixes Credits page-arrow updates and cursor restoration on close. Version 0.1.8 restores the Speech Text toggle and remembered preference while retaining readable unvoiced dialogue. Version 0.1.7 fixes the Options load empty state, restores the visible mandatory Speech Text checkbox and recovers the original Credits script. Version 0.1.6 adds a Hot Keys overview to Options and implements the M music toggle. It retains the numeric keypad support introduced in 0.1.5. It retains the borderless fullscreen and Alt+Enter window switching introduced in 0.1.4; the extended stability and sanitizer results below were recorded on 0.1.0.

The reference is a separate SAGA2 build at revision `1a3e816afd5ddc41cc2a5c51a5da292e6d61758c`, modified only by the supplied reference patches. Successful startup with DOS resources was verified before separating the engine. The missing `FTA2WIN.EXE` dependency was resolved by extracting the actual DOS resources.

## Code Health minimum 7.1 (2026-12-12)

A fresh baseline scan identifies 20 files below 7.1. All now meet the target,
without scoring suppressions, threshold changes or dependency upgrades. The final
measurement covers 347 C++, header and Python files under `src/`, `tests/` and
`tools/`: 286 have numeric scores and 61 headers are unscored. The minimum rises
from **7.01 to 7.10**. The new data-free capture regression scores 9.38. Full
measurements and evidence are in [the minimum-7.1 record](../research/code-health-7.1-validation.json).

Focused helpers retain tile clipping, pixel-copy direction and integer widths,
typed world-record stride, glyph advances, surface precedence, sprite order,
damage notifications, actor-selection RNG calls and OPL timer ordering. Native
probes and Python tooling retain their original cases and traversal order. An
initial shared capture validator omitted the spell panel dimension; integration
caught the missing filename. Explicit dimensions and three public regressions now
require all 24 captures and reject missing panels and incorrect aspect ratios.

Linux Release and ASan/LSan builds pass all 13 public tests. Both classic and both
widescreen Release processes, plus an English-startup localization process that
exercises all four languages, match the original build: 2,229 image/raw outputs,
92 metadata files, 2,604 chunks across 84 saves and 217 PNG payloads are identical.
The localization case retains 185 script/appearance pairs, 7,828 document spreads,
23,948 redraw comparisons and 14,200 wheel checks. Both classic processes match
a freshly run, incrementally rebuilt pinned reference in two images, four
simulation checkpoints and all 30 original chunks in each of two saves, allowing
only the existing 113-pixel About icon. All 54 original files remain unchanged.

Focused comparisons also match 1.2 million four-channel OPL frames, 4,000 pixel
scrolls, 4,000 tile draw/mask cases, 4,000 text draw/wrap cases and eight typed
object/actor/world name cases. The rendering/audio fixture passes ASan/LSan with
leak detection enabled. Six compiled localization catalogs are byte-identical.
Both classic and both widescreen ASan/LSan processes, plus English-startup
localization, pass with leak detection enabled outside the sandbox. They match
all Release captures, metadata and saves, including the 217 PNG payloads. Both
classic sanitizer processes also pass the same pinned-reference comparisons.

Windows/macOS, hardware input/audio acceptance, a real CD voice audit, separate
non-English startup processes, distribution packaging and a full playthrough were
not performed. Scores at 7.1 remain yellow; development-alpha status is unchanged.

## Two lowest Code Health files, second pass (2026-12-12)

A fresh 346-file CodeScene scan again returns 285 numeric scores and 61 unscored
headers. Three files tie at the minimum of 7.01; ascending path order selects
`src/audio/miles_adlib.cpp` and `src/platform/probe_mental_scroll.cpp`. Helper
extraction raises them to **7.52** and **8.20**, respectively. `objects.cpp` remains
at 7.01. No rules, suppressions, thresholds or dependency pins changed. Full
measurements are in [the second-pass record](../research/code-health-two-worst-round2-validation.json).

Miles circular allocation, priority collection, gain and dual-OPL2 panning retain
their integer arithmetic and update order. Mental-scroll category fixtures end
before loading rebuilds object/window pools; all 26 original assertion sites,
messages, scenario ordering, counters and captures remain. Each widescreen process
still checks all 72 category combinations, 1,680 wheel assertions, 216 placeholders,
504 redraws, 216 category paths, 72 ability interactions and 24 save/load cases.

Linux Release and all 12 public tests pass. Both classic and both widescreen
processes pass for the original and changed code. All 1,498 image/raw outputs,
90 metadata files and 2,414 chunks across 78 saves are byte-identical. Both classic
processes also match a freshly run, incrementally rebuilt pinned reference in
two images, four simulation checkpoints and all 30 original chunks in each of two
saves, allowing only the existing 113-pixel About icon. All 54 original files
remain unchanged.

A synthetic Miles comparison matches 1,572,864 stereo frames, 12,288 physical
allocation cases and 12,288 priority-pair cases across OPL3/dual OPL2/OPL2,
Miles 2/3 and both allocation modes. The instrumented driver/fixture passes
ASan/UBSan/LSan with identical output and leak detection enabled outside the
sandbox, after sandbox thread inspection failed under ptrace. The complete Debug
engine builds with ASan and passes all 12 public tests with leak detection enabled.
Both complete widescreen sanitizer processes pass with leak detection enabled and
match all 834 Release image/raw outputs, 46 metadata files and 1,362 chunks in
44 saves exactly.

Windows/macOS, hardware audio, a real CD voice archive audit, separate localization
integration and a full playthrough were not performed. Both selected files remain
in the yellow score range; development-alpha status is unchanged.

## Two lowest Code Health files (2026-12-12)

A fresh CodeScene scan covers all 346 tracked C++, header and Python files in
`src/`, `tests/` and `tools/`: 285 have numeric scores and 61 headers are unscored.
The two lowest files, `src/audio/midiparser.cpp` and `src/saga2/shorten.cpp`, both
started at 7.00. Focused helper extraction raises them to **7.78** and **7.29**;
the supporting MIDI header remains 10.00. The repository minimum becomes 7.01.
Rules, thresholds, dependency pins and serialized layouts are unchanged. See
[the complete measurement and validation record](../research/code-health-two-worst-validation.json).

MIDI note reuse, ordered note shutdown and loop-boundary checks have explicit
helpers. Shorten header validation and residual decoding are separate steps,
with one bit reader retained across header and audio blocks. Direct comparisons
against the original implementations match 6,000 MIDI and 24,414 Shorten cases,
including truncated and corrupted streams. The same fixture and both changed
implementation units pass ASan/UBSan with identical results; the remaining engine
library is Release and leak detection is disabled.

Linux Release and all 12 public tests pass. Both classic integration processes
pass for the original and changed code: all 664 image/raw captures, 44 metadata
files and 1,052 chunks across 34 saves are byte-identical. Both changed processes
match a rebuilt and freshly run pinned reference in two images, four simulation
checkpoints and all 30 original chunks in each of two saves, allowing only the
existing 113-pixel About icon. All 54 original files remain unchanged.

This environment uses SDL's console build with dummy video/audio for integration.
Windows/macOS, hardware audio, a real CD voice archive audit, separate widescreen
and localization scenarios, full-engine sanitizers and a full playthrough were
not run. Some complex methods remain and both selected files still have yellow
Code Health scores. Development-alpha status remains.

## Kwarrel position investigation (2026-12-04)

Evidence is recorded in [`research/kwarrel-validation.json`](../research/kwarrel-validation.json).
The user reports a different encounter position after arriving later in a new
game, while an immediate visit finds Kwarrel at the expected spot. His complete
startup actor record matches the original DOS `999.SAV`, including position
`(12456, 12216, 8)` and schedule 1648. Positions and parent worlds match for all
511 resource-defined actors; eight generated actors have different positions.
Once activated near the party, the original schedule assigns Kwarrel a tethered
wander region. Remaining at his initial street position is not an invariant.

A cache-only inspection helper moves the party near Kwarrel, records 51 position
checkpoints through frame 1000, and saves at frames 20, 200 and 1000. All Kwarrel
positions match equivalent temporary instrumentation in the pinned reference.
However, RNG differs from the frame-120 sample, and later actor, motion, task,
speech and script chunks are not identical. The older preserved native engine
produces the same Kwarrel position/RNG trace as the current engine. The cause of
the longer reference divergence is unresolved; this scenario does not establish
full village simulation parity or reproduce the user's DOS encounter.

The investigation also found an independent upstream defect: a fully clipped
composite sprite left its terrain-obscured output unassigned, then the object
renderer read that uninitialized boolean. Both native and reference renderers now
initialize the output before clipping. A synthetic four-edge regression fails
against the uncorrected library and passes after the correction. This removes
the flag-only actor-save difference at frame 20, but does not resolve the later
RNG/task divergence and is not established as the cause of the reported movement.

Linux Release builds and public CTest pass 12/12. Both classic and both widescreen
integration processes pass. Both classic processes match the rebuilt reference's
two images, four checkpoints and all 30 original chunks in each of two saves,
allowing only the existing About icon. ASan public tests pass 12/12 and both
classic processes pass with matching standard reference comparisons, with leak
detection disabled. ASan widescreen was not rerun. LeakSanitizer cannot run under this sandbox's ptrace
environment. All 54 original files remain unchanged. Windows/macOS execution,
a matching DOS replay and a full playthrough were not performed. No actor
placement, schedule or original data was changed. Development-alpha status remains.

## Code Health minimum 7.0 (2026-12-02)

Completed checks are recorded in
[`research/code-health-7-validation.json`](../research/code-health-7-validation.json).
The complete file-level scan covers 346 C++, header and Python files under
`src/`, `tests/` and `tools/`: 285 have numeric scores and 61 headers are unscored.
The minimum is **7.00**. All 49 files previously below 7 meet the target; the new
shared terrain implementation scores 10. No scoring rules, suppressions,
thresholds or dependency pins changed.

The refactoring factors tile-volume classification, surface selection, target and
nearby-cell ordering, tile/roof traversal, motion archive payloads, blocked walks,
projectiles, morale, equipment restoration, inventory input, dialogue setup and
pixel operations. Direct and cached terrain queries explicitly retain their
16-bit and 32-bit height arithmetic and distinct raised-surface tolerances.
MIDI timer/recycling, XMIDI container parsing, Miles register updates and Nuked
rhythm/register dispatch preserve event and sample ordering. UI probes own their
scenario state and advance through explicit phases; all existing cases remain.

Linux Release, Linux ASan/LSan and Zig Windows builds pass, with 12/12 public tests
in each suite. Windows C++ tests execute on the native Windows host. Release
classic, widescreen and English/Czech localization with verified optional voices
match the previously validated minimum-6.5 outputs: all 2,960 image/raw outputs,
94 metadata files and 2,794 chunks in 90 saves are exact. The starting source
fingerprints and preserved binary hash were verified before reusing that baseline.

ASan/LSan classic and widescreen (four processes) pass without memory errors and
match all Release captures, metadata and save chunks. Both classic processes in
Release and ASan/LSan match the rebuilt pinned ScummVM reference in two images,
four simulation checkpoints and all original save chunks, allowing only the
existing 113-pixel About-icon difference. All eight villager-death cases pass.

Focused before/after checks match 1.2 million Nuked four-channel frames, 204,800
Miles stereo frames, 12 MIDI and 12 XMIDI scenarios with 6,000 timer steps each,
24,000 lines, 8,000 blits and 4,000 packed images. The shared terrain classifier
matches 307,200 original-style queries, including 4,570 cases where using the
wrong height width changes the result. Localization exports match 19,023 entries;
six generated catalogs and three review audits are identical. All 54 original
files remain unchanged.

This pass does not execute macOS, ASan/LSan localization, a new complete Windows
gameplay run, or a full playthrough. No new runtime ZIP was assembled. The product
remains a development alpha.

## Code Health minimum 6.5 (2026-12-02)

Completed checks are recorded in
[`research/code-health-6.5-validation.json`](../research/code-health-6.5-validation.json).
A fresh file-level CodeScene scan covers all 344 C++, header and Python files
under `src/`, `tests/` and `tools/`: 284 have numeric scores and 60 headers are
unscored. The minimum is **6.51**. All 29 files previously below 6.5 meet the target,
including every new implementation unit. Nine new C++ units and three private
headers are included; two of those headers have inline code and numeric scores.
No scoring rules, suppressions, thresholds or dependency pins changed.

The refactoring separates object-native script bridges, opcode execution, weapon
prototypes, specific spell effects, HUD callbacks, keyboard routing, placards,
localized font construction and inventory/Options probe cases. Shared helpers
retain original integer widths, opcode/stack semantics, callback order, sprite
composition, page/image token mutation, path queue and RNG behavior. Original
licence notices are retained and provenance is updated.

Linux Release, Linux ASan/LSan and Zig Windows builds pass, with 12/12 public tests
in each suite; Windows C++ tests execute on the native Windows host. Release passes
classic, widescreen and English/Czech localization with verified optional voices.
Against fresh runs of the preserved pre-change binary, all 2,960 image/raw outputs,
94 metadata files and 2,794 chunks in 90 saves are exact. Both classic processes in
Release and ASan/LSan match the rebuilt pinned ScummVM reference in two images,
four simulation checkpoints and every original save chunk, allowing only the
existing 113-pixel About-icon difference. All eight villager-death cases pass.

ASan/LSan passes classic, widescreen and separate English/Czech localization
scenario checks without memory errors. Classic, widescreen and English localization
also have exact save parity. The independent Czech startup used different display
settings: its images and scenario checks match, but ACTR/OBJS save chunks differ.
Attempts to repeat that case using the English process's saved configuration were
interrupted, so matching-configuration Czech save parity under ASan/LSan remains
incomplete. Full Release save parity is verified for both initial languages.

Focused before/after checks also match 24,000 line cases, 204,800 Miles stereo
frames and 12 XMIDI scenarios with 6,000 timer steps, including loops, branch
resolution and callback events. Localization exports match all 19,023 entries;
six generated catalogs and three review audits are identical. All 54 original
installation files remain unchanged. Hosted MSVC/GNU 11 and native macOS builds,
manual hardware validation and a full playthrough remain unverified. Distribution
packaging was not repeated, and previous Windows ZIPs are unchanged.
Development-alpha status is retained.

## Code Health minimum 6.0 (2026-12-02)

Completed checks are recorded in
[`research/code-health-6-validation.json`](../research/code-health-6-validation.json).
The fresh file-level CodeScene scan covers all 332 C++, header and Python files
under `src/`, `tests/` and `tools/`: 273 have numeric scores and 59 headers are
unscored. The minimum is **6.00**; all 41 files previously below 6.0 now meet the
target. The 29 new C++ units and seven new headers are included. No scoring rules,
suppressions, thresholds or dependency pins changed.

The refactoring separates script scheduling, actor bridges and goals, object
simulation and actions, input handling, glyphs, map picking, motion restoration,
path checks, MIDI seeking, instrument banks and OPL envelopes. Shared helpers
retain callback, RNG, pool-exhaustion and rendering order, including original
integer widths. Imported notices remain in the derived files and provenance is
updated. The pathfinding change also removes the terminal label rejected by the
supplied Linux and Windows C++20 builds; its separate evidence is below.

Linux Release, Linux ASan/LSan and Zig Windows builds pass, with 12/12 public tests
in each suite; Windows C++ processes execute on the native Windows host. Release
and sanitizer builds each pass classic, widescreen and English/Czech localization
with verified optional voices. Against fresh runs of the pre-change binary, all
2,960 image/raw outputs, 94 metadata files and 2,794 chunks in 90 saves are exact;
the sanitizer outputs match Release as well. The rebuilt pinned ScummVM reference
matches both classic processes in Release and ASan/LSan: two images, four simulation
checkpoints and every original save chunk, allowing only the existing 113-pixel
About-icon difference. All eight villager-death cases pass.

Focused before/after checks also match 1.2 million four-channel OPL frames,
204,800 Miles stereo frames, 12 MIDI-seek scenarios with 6,000 timer steps and
7,158 emissions/states, and 24,000 clipped/unclipped line cases. All 54 original
installation files remain unchanged. A final unused-declaration cleanup was
followed by rebuilding and rerunning all three public suites; the affected score
is unchanged. Workflow lint and strict C++20 syntax checks pass. Hosted GNU 11/MSVC
jobs, native macOS, manual hardware input and a full playthrough remain unverified.
Distribution packaging was not repeated, and previous Windows ZIPs are unchanged.
Development-alpha status is retained.

## CI pathfinding C++20 portability (2026-12-02)

The supplied Linux GNU 11.4 and Windows MSVC 19.44 logs for commit
`8b05486cc18bb6a6b0ee39d8e735c8075d1f5d67` fail in
`PathRequest::collectObstacleVolumes`: `big_break:` ends the function without a
following statement. That syntax requires C++23, while the project uses C++20.
Obstacle-volume registration now returns its pool-exhaustion result to the outer
loop, preserving registration order and eliminating the `goto` and terminal label.

Evidence is recorded in
[`research/ci-pathfinding-label-validation.json`](../research/ci-pathfinding-label-validation.json).
The original translation unit fails locally with `-std=c++20 -pedantic-errors`;
the corrected unit passes. Linux Release and Zig Windows builds pass, along with
12/12 tests on Linux, native Windows and Linux ASan/LSan. Workflow lint passes.
Hosted GNU 11/MSVC jobs have not been rerun. The earlier SDL capability checks,
Wayland XML warnings and Node.js action warnings did not cause these failures.

## Code Health minimum 5.5 (2026-12-02)

Results are recorded in [`research/code-health-5.5-validation.json`](../research/code-health-5.5-validation.json).
A fresh scan attempts all 296 C++ implementation/header and Python files under
`src/`, `tests/` and `tools/`: 244 receive scores and 52 headers return no score.
Every scored file reaches 5.5; the minimum is 5.50. All thirty-two previously
sub-5.5 files improve. No metric suppressions, threshold/rule changes, dependency
upgrades or serialized layout changes are introduced. Scores are file-level.

Linux Release and ASan/LSan builds pass 12/12 public tests. Each build passes two
classic, two widescreen and two localization processes, with the verified local
English CD voice archive in localization. Leak detection remains enabled through
host thread inspection. Eight original villager-death scenarios pass in Release.

Compared with baseline commit `6505d2f99ad02f6606147f90e2baa8b545ec45c2`, all
2,960 PPM/portrait-RAW captures, 94 metadata files and 2,794 chunks across 90 saves
are identical, including native metadata. Release and sanitizer results match
the same complete set. Scenario refactoring retains all cases, captures,
counters and assertions. The rebuilt pinned reference matches both Release and
both sanitizer classic processes: two images, four simulation checkpoints and
all thirty original chunks in each of two saves. Only the existing 113-pixel
About icon difference is allowed.

Differential OPL3 checks match 1.2 million four-channel frames in both stereo
extension modes. Synthetic MIDI playback and seek checks match all 7,158 emitted
events and tracker states across twelve scenarios and 6,000 timer steps. A Miles
driver comparison using the verified original instrument banks matches 204,800
stereo frames across polyphony, note-on/off, modulation, volume/expression,
panning, pitch bend, source volume and user volume/scaling changes.
All 54 original installation files remain unchanged.

Windows/MSVC, macOS, distribution packages, manual hardware input and a full
playthrough were not rerun for this pass. The previous Windows ZIP remains
unchanged. Development-alpha status is retained.

## Code Health minimum 5.0 (2026-12-02)

Results are recorded in [`research/code-health-5-validation.json`](../research/code-health-5-validation.json).
A fresh scan attempts all 296 C++ implementation/header and Python files under
`src/`, `tests/` and `tools/`: 244 receive scores and 52 headers return no score.
Every scored file reaches 5.0; the minimum is 5.01. All seventeen previously
sub-5.0 files improve. No metric suppressions, threshold/rule changes, dependency
upgrades or serialized layout changes are introduced. Scores are file-level.

Linux Release and ASan/LSan builds pass 12/12 public tests. Each build passes two
classic, two widescreen and two localization processes, with the verified local
English CD voice archive in localization. Leak detection remains enabled through
host thread inspection. Eight original villager-death scenarios pass in Release.

Compared with baseline commit `482da8bfc47be8f63358e637751065a2a85bf563`, all
2,960 PPM/portrait-RAW captures, 94 metadata files and 2,794 chunks across 90 saves
are identical, including native metadata. Release and sanitizer results match
the same complete set. The rebuilt pinned reference matches both Release and
both sanitizer classic processes: two images, four simulation checkpoints and
all thirty original chunks in each of two saves. Only the existing 113-pixel
About icon difference is allowed.

Differential OPL3 checks match 1.2 million four-channel frames in both stereo
extension modes. Synthetic MIDI playback and seek checks match all 7,158 emitted
events and tracker states across twelve scenarios and 6,000 timer steps.
All 54 original installation files remain unchanged.

Windows/MSVC, macOS, distribution packages, manual hardware input and a full
playthrough were not rerun for this pass. The previous Windows ZIP remains
unchanged. Development-alpha status is retained.

## Code Health minimum 4.5 (2026-12-02)

Results are recorded in [`research/code-health-4.5-validation.json`](../research/code-health-4.5-validation.json).
A fresh scan attempted all 296 C++ implementation/header and Python files under
`src/`, `tests/` and `tools/`: 244 received scores, while 52 headers returned no
score. Every scored file reaches 4.5; the minimum is 4.52. All thirteen previously
sub-4.5 files, the extracted map/exploration probe and the existing indicator file
receiving the portrait widget were measured. No metric suppressions, threshold
changes or dependency upgrades were used. Scores remain file-level measurements.

Linux Release and ASan/LSan builds pass 12/12 public tests. Each build passes two
classic, two widescreen and two localization processes. Leak detection remains
enabled on the host because sandbox thread inspection prevents LeakSanitizer
completion. Public Git-tool tests use an isolated temporary directory and ignore
global/system Git configuration. Eight original villager-death scenarios pass in
Release.

The prior integration source fingerprints match baseline commit
`15fef12d4ae4d08d3bc20511b307203e3b1ba4bc`. Compared with that verified baseline,
all 2,960 PPM/portrait-RAW captures, 94 metadata files and 2,794 chunks across 90
saves are identical, including native metadata. Release and sanitizer outputs
also match all 1,498 classic/widescreen images and 2,414 chunks across 78 saves.
The rebuilt pinned reference matches both Release and both sanitizer classic
processes: two images, four checkpoints and all thirty original chunks in each of
two saves, allowing only the existing About icon.

Differential checks against the baseline match 1.2 million four-channel OPL3
frames in both stereo-extension modes. A synthetic MIDI driver trace matches all
7,158 emitted events and tracker states across twelve scenarios and 6,000 timer
steps, including smart/ordinary seeking, note recycling/expiration, multiple
subtracks, pause/resume, driver readiness and out-of-range seek restoration.

All 54 original installation files remain unchanged. Windows/MSVC, macOS,
distribution packaging, manual hardware input and a full playthrough were not
rerun for this pass. The previous Windows ZIP remains unchanged. Development-alpha
status is retained.

## Code Health minimum 4.0 (2026-12-02)

Results are recorded in [`research/code-health-4-validation.json`](../research/code-health-4-validation.json).
A fresh scan attempted all 294 C++ implementation/header and Python files under
`src/`, `tests/` and `tools/`: 243 received scores, while 51 headers returned no
score. Every scored file reaches 4.0; the minimum is 4.01. All ten previously
sub-4.0 files and every newly extracted implementation were measured. No rules,
thresholds or dependencies were changed. Scores are file-level measurements.

Linux Release and ASan/LSan builds pass, with 12/12 public tests in each. Both
builds pass two classic, two widescreen and two localization processes. Leak
detection stays enabled and runs on the host because sandbox thread inspection
prevents LeakSanitizer completion. One host public-test attempt hit a temporary
Git-repository cleanup race; all twelve pass with isolated temporary directories
and global/system Git configuration disabled. Eight original villager-death
scenarios pass in Release.

A pristine build of baseline commit `66af12cc84a416bd1eeb1e82d801b3ed2a5e173f`
matches 2,960 PPM/portrait-RAW captures, 94 metadata files and 2,794 chunks across
90 saves, including native metadata. Release and sanitizer classic/widescreen
outputs also match all 1,498 images and 2,414 chunks across 78 saves. The rebuilt
pinned reference matches both Release and both sanitizer classic processes: two
images, four checkpoints and all thirty original chunks in each of two saves per
process, allowing only the existing About icon. Differential checks against the
original implementation match 200,000 combat-target selections and their ordered
sensing calls, plus 1.2 million four-channel OPL3 frames across both stereo modes.

All 54 original installation files remain unchanged. Windows/MSVC, macOS,
distribution packaging, manual hardware input and a full playthrough were not
rerun. Development-alpha status is retained.

## Code Health refactoring (2026-12-01)

Results are recorded in [`research/code-health-refactoring.json`](../research/code-health-refactoring.json).
All ten files initially below Code Health 3.0 now exceed that threshold. All
extracted implementation files were measured too; the lowest measured score is
3.11. The changes separate responsibilities and simplify selected control flow
and mappings, without rule suppressions or dependency upgrades. Scores are
file-level measurements; existing class APIs and some complex legacy methods
remain.

Linux Release and ASan/LSan builds pass, with 12/12 public tests in each build.
Release and sanitizer builds each pass both classic processes and both widescreen
processes. Leak detection remains enabled; sanitizer execution uses the host
because sandbox thread-inspection restrictions prevent LeakSanitizer from
completing. Eight original villager-death cases also pass in Release.

A separately built baseline at commit `bd04c451f6d149ec3973b5e68195b0d2400c6c45`
matches all 1,498 integration images, 90 metadata files and 2,414 chunks across 78
saves, including native metadata. The rebuilt pinned reference matches both
Release and both sanitizer classic processes: two images, four simulation
checkpoints and all 30 original chunks in each of two saves per process, allowing
only the existing About icon difference. Synthetic comparisons against the
baseline match 262,144 enchantment cases, 262,144 equipment cases, 1,892,352 tile
hit tests and 1.2 million four-channel OPL3 frames across both stereo-extension
configurations.

All 54 original installation files remain unchanged. Windows/MSVC and macOS
builds/runtimes, manual hardware input and a full playthrough were not rerun for
this refactoring. Development-alpha status is retained.

## Ordinary pushes after version preparation (2026-10-11)

Version preparation now enables repository-local `push.followTags=true` after
creating the annotated release tag. The user can run `patch|minor|major` followed
by ordinary `git push`; preparation itself makes no network writes. Global Git
configuration is unchanged, and dry runs leave local configuration unchanged.

Linux CTest passes 12/12 with 28 release-tool cases. A new real-Git regression
uses a temporary bare remote with a configured upstream: preparation leaves the
remote branch and tags unchanged, then plain `git push` transfers both the new
commit and its annotated tag. A configuration-failure regression preserves the
created commit/tag and reports the explicit push command for recovery. These
checks use local temporary repositories, not GitHub publication. The project
version and actual repository configuration were not changed during validation.

## Manual branch releases (2026-10-11)

The supplied 17:44 UTC workflow log selected `master` and stopped before building
because release dispatch previously required `refs/tags/*`. Manual dispatch now
accepts a branch and an optional version tag. Resolution uses the existing tag's
commit when available, otherwise the selected commit and its matching CMake
version. Platform builds and publication check out that same immutable commit.
A missing tag is created only during publication after package audits. Branch
pushes continue to run Desktop builds; automatic releases additionally require
pushing the tag printed by the version command.

Linux CTest passes 12/12, including the expanded 26-case release suite. Actionlint
1.7.12 accepts all three workflows. Local execution of the actual resolution and
publication shell steps passes three synthetic scenarios: missing tag, existing
tag and refusal to publish after a tag changes commit. Each successful scenario
assembles and audits three synthetic platform ZIPs plus SHA256SUMS; GitHub CLI
publication is replaced with an argument-recording stub and receives the resolved
commit. This is local regression evidence, not a hosted Actions or live GitHub
release result. No remote tag, release or asset was written. Gameplay and native
platform builds were not rerun for this workflow/tooling change.

## Release version commands (2026-10-11)

`tools/release.py patch|minor|major` updates the CMake and current README version,
creates a release commit and an annotated tag, and prints an explicit push
command. `--dry-run` changes neither files nor Git. Historical evidence and
development-alpha status are retained.

Linux CTest passes 12/12. The expanded release suite separately passes 19 cases,
including version resets, byte-preserved line endings, real commits/annotated
tags in temporary Git repositories, dirty/staged/untracked rejection, existing
tags, README mismatch, dry runs and commit/tag failure handling. All three CLI
dry runs and local README/release-document links pass. The project version remains
0.0.1; no release commit, tag or push was made in this repository. Native
Windows/macOS execution and GitHub publication were not rerun for this tooling
change. Gameplay, original-data integration and distribution packaging were not
rerun. Development-alpha status is retained.

## Windows C1128 and map arrow controls in 0.0.1

The supplied GitHub Windows log fails during MSVC Release compilation of
`src/platform/localization.cpp` with C1128, because the generated four-language
catalog exceeds the ordinary COFF section count. The engine now enables
`/bigobj` under MSVC, following [Microsoft guidance](https://learn.microsoft.com/en-us/cpp/error-messages/compiler-errors-1/fatal-error-c1128).
Compiler optimization and pinned dependencies remain unchanged. A local Zig
Windows build is not evidence that the hosted MSVC job passed; the corrected
MSVC configuration still requires the next GitHub CI run.

Arrow keys now pan the open map viewport in screen directions, including SDL
key repeat. Existing Home/End/Page Up/Page Down movements, Escape, the close and
scroll buttons remain available. The original draw path clamps both isometric
coordinates to the world bounds. The UI dispatcher bypasses character case
conversion for special key codes, avoiding out-of-range toupper input. Game
movement outside the modal and exploration/save formats are unchanged.

Linux Release, Zig Windows x64 and Linux ASan/LSan builds succeed, and each public
CTest suite passes **12/12**. Two widescreen startup processes pass on each
platform. Each process exercises four aspect/sidebar combinations, 160 keys,
64 corner-boundary cases, sixteen key repeats, legacy diagonal keys, inverse
pixel restoration and unchanged party/RNG/exploration. Selected widescreen
before/after map captures were visually inspected for
expected vertical panning; the full sets of 417 PPM captures per startup match
between Linux and Windows, including all eight new map captures per process. Both
sanitizer processes use leak detection, with host execution for thread inspection.

The initial combined Windows run passed its first process; its second returned
1 without usable stdout because the private copy helper overwrote the log.
The helper now preserves stdout. An independent restart with the same current
engine and configuration passes, exits normally and passes all post-run
widescreen/exploration/sidebar/inventory validators, without an engine change.
The original failed attempt remains recorded in the local validation output.

Both classic Linux processes pass original-save import, save/load and controls.
The separate pinned reference is incrementally rebuilt and run in a fresh output
directory. Images match except the established 113-pixel information icon;
all four checkpoints and all thirty original chunks in each compared save match.
All 54 original installation files and the five existing dist files remain
byte-identical. Evidence is in [map control validation](../research/map-arrow-validation.json);
private captures, logs, extracted resources and copied saves remain under .cache/.
No hosted MSVC/macOS run, physical-keyboard check or full playthrough is claimed.
Development-alpha status remains.

## README, version reset and GitHub Releases in 0.0.1

Community Edition numbering restarts at 0.0.1 through the shared CMake version,
including CLI/About and package filenames. Earlier release packages and their
historical validation records remain unchanged. The README now uses emoji
headings, download/control tables and one explicitly requested 854 × 480 gameplay
preview. Its original detailed content remains in [the player guide](player-guide.md).
The preview was visually inspected; original artwork keeps its copyright and is
included only in sources, without a loose runtime installation.

Branch/PR CI and version-tag releases share one reusable desktop build workflow.
The release gate requires an exact CMake/tag match, successful builds/tests on all
three configured runners, matching source ZIPs, minimal player layouts and all
three platform assets. Publication generates SHA256SUMS and creates a prerelease
using contents-write permission only in its final job. Public assets exclude
proprietary data/voices/saves; local complete Windows packages are not selected.
Existing release assets are never overwritten. See [release instructions](releases.md).

Linux Release and Zig Windows x64 builds succeed. Both CTest suites pass **12/12**;
Windows C++ tests execute on the Windows host, with Python checks on Linux.
The new release suite has eleven synthetic cases covering exact tags, ambiguous
build output, all-platform/checksum gates, unexpected/private assets, missing
licences, source tampering/version mismatch and filename/root mismatch. The
existing twenty packaging tests also pass. Actionlint 1.7.12 validates all three
workflows; YAML and local documentation links were checked separately.

Real Linux and Windows engine ZIPs were assembled with corresponding sources and
passed the new public asset/CRC/source-manifest audits and checksum generation.
The extracted Linux root launcher reports Community Edition 0.0.1 from an
unrelated working directory in a path containing spaces and Czech characters.
The 54 original installation files and all five existing dist files remain
byte-identical. A final source-content audit is kept under .cache/ with the
packaging intermediates and validation logs.

No remote workflow, tag push or GitHub publication was performed in this change.
No macOS build/execution or new MSVC validation is claimed; macOS package layout
is tested synthetically and configured in CI. Gameplay integrations, reference
comparison and sanitizers were not rerun for documentation, version and release
automation changes; their previous results remain below. Manual hardware/audio
checks, complete translation review and a full playthrough remain pending.
Development-alpha status is retained.

## Community Edition identity and player packages in 0.1.48

The executable and new archives use `fta2-ce`; window titles, CLI output and player notices identify **Faery Tale Adventure II: Community Edition**. Existing profile settings and numbered saves are imported without overwriting newer files, copying extracted resources, following destination links or removing the previous profile. The Windows public suite exposed an inaccessible UNC-server ancestor during the migration guard; the guard now uses non-throwing ancestor inspection, and the corrected suite passes. Older release archives keep their original names and bytes. Separate Linux CLI checks cover fresh and existing profiles in Unicode paths, verifying that a fresh installation does not create an obsolete profile directory.

The localized status-bar information circle opens About with the product name, Dominik Hladík (2026), shared CMake version 0.1.48 and development-alpha status. Release Linux, Windows and ASan/LSan integrations each pass 32 combinations of language/aspect/sidebar/panel, all three close methods, centered geometry, tooltip rendering, reserved status-text space and zero text overflows. Each also retains the four-language Options/document/save matrix: 64 menu and live-options cases, 7,828 document spreads and 217 PNG screenshots. The About screens were visually inspected in English, Czech, Spanish and French. All 719 PPMs, twelve portrait buffers and 217 PNG payloads match Linux and Windows.

Linux Release, Windows x64 and final Linux ASan/LSan public suites pass **11/11**. Packaging has 20 synthetic tests, including common Windows/Linux/macOS layouts and rejection of unnecessary runtime files. Three new reference tests ensure the default remains strict, a partial icon or changes outside its circular boundary fail, and original save chunks remain strict. The pinned reference was incrementally rebuilt and freshly run. Linux's two classic processes, the relocated Linux player package and the complete Windows package match all four checkpoints and all 30 original chunks in each compared save. Their two reference images differ only in the explicitly allowed 113 information-icon pixels.

Both actual runtime packages use root launchers, `START-HERE.txt`, `bin/`, `licenses/` and embedded corresponding `source/`; Linux/macOS SDL libraries live under `lib/`. Developer material stays inside the source ZIP. Zig runtime notices are installed only for MinGW-family builds. The relocated Linux launcher passes unrelated-working-directory and Unicode-path startup, shared-SDL discovery and the classic data integration. The complete Windows preflight passes twelve startup, root-launcher/icon, relocation, Unicode-argument, Print Screen, data-precedence/error and original-save checks, retaining exactly eight verified game inputs and one verified English voice archive. Final archives are audited separately against workspace source/binary bytes and SHA-256 sidecars.

All 54 original files and eight previous ZIPs remain unchanged. Evidence is in [Community Edition validation](../research/community-edition-0.1.48-validation.json). macOS packaging structure is covered synthetically and by the updated CI configuration; no macOS build/execution, new MSVC build, manual physical-input/audio acceptance, complete translation review or full playthrough is claimed. These checks retain development-alpha status.

## Spanish and French 0.1.48

Options now offers English, Čeština, Español and Français in the compact radio modal, with E/C/S/F shortcuts. Apply commits immediately and refreshes open controls; a later subtitle preference survives same-language Apply and restart. Voices remain English. Spanish/French preserve the original Julian/Phillip/Kevin artwork and J/P/K initials; Czech keeps Julián/Filip/Kevin and J/F/K. Western bitmap glyphs are composed in memory, including cedillas, tildes, accents, ligatures and rotated inverted punctuation. NLOC keeps version 1 and its record layout, accepting language values 1/2/3 and independently restoring mixed pending speech. Original SPCH bytes and the global user preference remain separate.

Each new language has 211 edited UI entries and the same 19,023 game candidates as Czech. Spanish still has 8,292 drafts and 19,005 missing review decisions; French has 8,447 drafts and 18,949 missing review decisions. Both have zero missing entries, invalid source fingerprints, marker changes or invalid recorded decisions. The completeness gate deliberately fails. New review journals cover actual individual corrections; automatic generation and lowercase normalization are not counted as a full semantic review. Local model provenance is in the [localization notes](../localization/README.md#spanish-and-french-drafts-in-0148). No original text, models, extracted fonts or captures are distributed in sources.

Linux Release, Zig Windows x64 and Linux ASan/LSan public suites pass 10/10; the synthetic Python catalog suite has 12 tests. Native Linux and Windows each pass Spanish/French-startup processes with voices, and a final French count recheck; ASan/LSan passes English/Czech-startup processes without voices and the final recheck. Every process exercises all four languages, both aspects, both sidebars and Options variants: 64 menu cases, 192 radio clicks, 64 live-settings cases, 288 mana hovers, 3,453 NAME tooltip measurements, 32 file dialogs, 1,328 placards and zero overflows. Its 185 document script/appearance pairs generate 7,828 spreads, 23,948 redraw comparisons, 14,200 wheel checks and 1,456 multi-page instances. Each process saves 217 PNGs and checks mixed Spanish/French active/pending speech roundtrips without modifying canonical text. Selected interface, Credits, speech and scrolled document captures were visually inspected; full narrative linguistic review remains outstanding.

All 1,374 PPMs, 24 portrait buffers and 434 PNG payloads match between the two Linux and Windows startup processes. A further final-binary French-startup comparison matches 687 PPMs, twelve portrait buffers and 217 PNGs. The reference was incrementally rebuilt at the pinned revision and freshly run. Both Linux classic processes and native Windows classic checks match two images, four checkpoints and all 30 original chunks in each compared save. The corrected complete Windows preflight passes twelve package/launcher/icon/relocation/Unicode-path/startup/original-save checks. That package preflight preceded the final French zero-count-only correction; final binaries passed public tests and the full four-language runtime matrix again.

All 54 original files and seven older release ZIPs remain unchanged. The new complete Windows ZIP retains the simplified runtime layout, eight allowlisted inputs, verified English voices and matching embedded data-free sources. Evidence is recorded in [localization validation](../research/romance-localization-0.1.48-validation.json) and [Windows validation](../research/windows-0.1.48-validation.json). Final ZIP auditing and SHA-256 records remain outside embedded sources. No complete playthrough, complete story-branch acceptance, native MSVC/macOS build or manual physical-keyboard/audio validation is claimed. Development-alpha status remains.

## Immediate Options and simplified Windows package 0.1.47

Every Options preference now applies while the dialog remains open. Aspect ratio, sidebar layout and the game clock commit after input dispatch; Night previews the original palette immediately. Language still requires Apply in its child dialog. Preferences persist on closing Options. Existing controls and floating inventories survive repeated resizing, Options recenters, and changed presentation discards stale saved backgrounds. Label bounds include outlines at the original font size.

Linux Release, Zig Windows x64 and Linux ASan builds pass. CTest passes 10/10 for Linux, native Windows C++/Linux Python, and host ASan/LSan. Two language processes pass on each of Linux with voices, host ASan/LSan without voices, and the native complete Windows package with bundled voices. Each adds 32 live-settings cases across both languages, aspects, sidebar layouts, Options variants and panel modes, including repeated resize, inventory preservation, immediate Night palette, other toggles and unchanged slider values. Existing language, screenshot, document and speech save checks also pass, with zero measured overflow. All 680 Windows/Linux PPMs, twelve portrait buffers and 218 PNG payloads match. Selected Czech classic/wide and original/alternate sidebar captures were visually inspected.

Both widescreen integration processes pass, including inventory, exploration, clock and save/load checks. The Linux classic first/restart and packaged Windows classic processes match a fresh pinned-reference run: two images, four checkpoints and all 30 original chunks in each of two saves. The pinned reference was rebuilt incrementally. Twelve native Windows package checks pass, including launcher icons and Unicode relocation, with Print Screen window-message input before and after relocation. These automated checks do not establish physical keyboard/audio behavior or a full playthrough.

The complete Windows package now has 26 files instead of 99. Its root contains the launcher and START-HERE; bin, data, media, licenses and source hold the remaining files. Developer documentation, research, provenance and loose icon files remain only inside the mandatory matching source ZIP. Compact notices remain directly accessible, and bin/package.json consolidates the input, voice and source hashes. Unchanged English voices dominate the download, so file cleanup saves less than one MiB. All 54 original files and six older named release ZIPs remain unchanged. Existing CPack staging and an unfinished temporary ZIP were moved intact from dist to .cache. Final archive auditing and SHA-256 records are kept outside the embedded sources.

Evidence is in [`research/live-options-0.1.47-validation.json`](../research/live-options-0.1.47-validation.json) and [`research/windows-0.1.47-validation.json`](../research/windows-0.1.47-validation.json). The existing Czech completeness gate still reports 4,227 drafts and 15,598 missing review decisions, with no missing entries or invalid fingerprints/formatting. Full Czech linguistic/story-branch acceptance, native MSVC/macOS, manual hardware checks and a full playthrough remain pending. Development-alpha status is retained.

## Screenshots, immediate language Apply and Windows launcher 0.1.46

Print Screen now saves the last presented native frame as PNG, including the cursor and tooltip. Exclusive filenames prevent overwrites; paths follow the executable rather than the working directory, with protected original-data boundaries and a user/save-directory fallback. The original PPM integration capture is unchanged. The Hot Keys overview includes the new shortcut with tighter row spacing. Four short Czech UI translations were reviewed for the capture action and its result messages; the game catalog and its linguistic review journal were not changed.

Language Apply now commits after the Language modal is removed, while Options remains open. Caption bindings own their English source strings and original font pointers, so both directions restore the appropriate text/font without rebuilding controls or losing settings. The shared refresh updates UI, tooltip and status text; closing Options discards its obsolete saved background and redraws the game. Entering Czech enables subtitles immediately; applying already-active Czech preserves a manually disabled preference. Display-mode changes still wait until Options closes. Speech ownership and NLOC remain unchanged.

At the user's choice, Windows packages have a root `Faery Tale Adventure II.exe` GUI launcher with the existing icon. It starts the actual engine under `bin/`, forwards Unicode arguments and exit codes, and opens no console. A portable Shell Link was investigated but its icon was unreliable before first launch; the root EXE replaces that approach.

Linux Release, native Zig Windows and Linux ASan/LSan CTest suites pass 10/10 each. The new screenshot test verifies decoded pixels, palette/cursor transparency, the last presented rather than modified frame, both native resolutions, repeat suppression, filename collisions, Unicode paths, fallback/error handling and original-data protection. Leak inspection required host execution because the restricted sandbox prevents LeakSanitizer's thread inspection; both successful original-data sanitizer processes used leak detection.

Two localization processes pass on each of Linux Release with voices, Linux ASan/LSan without voices, and the complete native Windows package with bundled voices. Each covers 32 menu cases, 96 radio clicks, immediate Apply, Cancel, restart, unchanged-language subtitle preservation, 144 mana hover cases, 16 file dialogs, 664 placards and 3,824 document spreads with zero measured overflow. Each also saves 109 PNGs across gameplay, Language, open Options, Hot Keys, books, scrolls and parchment. All 552 Windows/Linux PPM captures, twelve portrait buffers and the encoded payloads of all 218 PNGs match. Selected Czech Options and Hot Keys captures were visually inspected.

The complete Windows package passes twelve startup, launcher, relocation, data-priority/error, override and original-save checks. The shell exposes the same icon for the root launcher and engine before and after moving to a path with spaces and Czech characters. Additional native window-message input saves two screenshots before and two after relocation into the package root, with repeated key-downs ignored; this does not establish physical-key behavior or desktop shortcut interception. The Linux classic first/restart processes and packaged Windows classic scenario match the existing pinned reference's images, checkpoints and all original save chunks. The reference artifacts were reused rather than rebuilt or rerun.

All 54 original files and older release ZIPs remain unchanged. The complete 0.1.46 ZIP contains eight verified DOS inputs, verified English voices and matching data-free sources; final CRC/content/source checks and SHA-256 records remain outside the embedded source archive. Evidence is recorded in [`research/screenshot-language-0.1.46-validation.json`](../research/screenshot-language-0.1.46-validation.json) and [`research/windows-0.1.46-validation.json`](../research/windows-0.1.46-validation.json). Full Czech linguistic/story-branch acceptance (including 4,227 existing drafts), native MSVC/macOS confirmation, physical keyboard/audio checks and a full playthrough remain pending. Development-alpha status is retained.

## Mana tooltip localization 0.1.45

The six mana labels already had reviewed Czech catalog entries, but the indicator callback formatted hardcoded English prefixes. The complete numeric tooltip then could not match a catalog key. The callback now uses its existing localized RED/ORANGE/YELLOW/GREEN/BLUE/VIOLET_MANA definitions before formatting the unchanged current/base values. Czech displays, for example, `Modrá mana: 29/28`; English retains its original text.

The original-data localization probe adds 144 hover cases per process: six colors, three brothers, two languages, both aspect ratios and both sidebar layouts. Language changes reuse the same hover coordinates through the native UI dispatcher. Actual composed cursor pixels, dimensions and numeric values must match independently specified English/Czech labels; eight blue-mana cursor captures per process remain private. The new check fails on the unfixed engine's first Czech red tooltip. A selected corrected Czech cursor bitmap was visually inspected.

Linux Release and native Zig Windows CTest suites pass 9/9 each. Both localization startup processes pass on both platforms with verified voices, and all 488 PPM captures match. The Linux classic first process and a separately rerun restart pass original-save, resource extraction and UI checks and match the existing pinned reference's images, checkpoints and original save chunks. The initial combined runner was terminated during its second process; the complete first process was retained and the restart rerun in a fresh directory. ASan/LSan and the eight-case Windows package startup/relocation/error suite were not rerun for these prefix substitutions; their latest results remain documented for 0.1.44.

Results and packaging checks are recorded in [`research/mana-tooltip-0.1.45-validation.json`](../research/mana-tooltip-0.1.45-validation.json). Original data, catalog/review states, mana calculations and save formats remain unchanged. Full Czech review and a complete playthrough remain pending; development-alpha status is retained.

## Document page redraw 0.1.44

Scrolling a widescreen scroll or parchment could overprint new text on earlier pages in either language. The temporary composition buffer used a local clip where the decorated-window renderer requires screen coordinates, so centered vertical documents could miss the background redraw entirely. Passing the document screen extent restores the original artwork before every text/image render. A new regression check failed on the unfixed engine at script 131, parchment page 1, English widescreen, and passes after the correction.

Each localization process covers 185 script/appearance pairs across both languages, aspect ratios and sidebar layouts: 3,824 spreads, 11,724 pixel comparisons, 6,960 wheel-dispatch checks and 708 multi-page document instances. Incremental page drawing is compared with a full window repaint; clean pixel buffers then verify reverse navigation, forward wheel navigation and page limits. Two Linux Release processes with voices, two Linux ASan/LSan processes without voices and two packaged native Windows processes with bundled voices pass, with zero text overflow. All 472 Windows PPM captures and twelve portrait pixel buffers match Linux, including 32 scroll/parchment paging captures per process. Selected Czech widescreen captures were visually inspected for readability; this is not a complete language review.

Linux Release, Zig Windows and Linux ASan/LSan CTest suites pass 9/9 each. Both fresh Linux classic processes and the packaged Windows classic scenario retain the pinned reference's two images, four simulation checkpoints and all 30 original chunks in each compared save. Existing pinned reference artifacts were reused; the reference was not rebuilt or rerun for this correction. Exhaustive new wheel checks enter the native UI dispatcher, while the existing classic scenario separately checks SDL wheel translation and fractional/blocked input. Implementation evidence is in [`research/document-redraw-0.1.44-validation.json`](../research/document-redraw-0.1.44-validation.json); complete Windows package checks are recorded in [`research/windows-0.1.44-validation.json`](../research/windows-0.1.44-validation.json).

Original data, translation/review status, voice/subtitle preferences and save formats are unchanged. Full Czech review, native MSVC/macOS confirmation, manual hardware/audio testing and a full playthrough remain pending. Development-alpha status is retained. Private screenshots, original text/resources and integration saves remain under `.cache/`.

## Czech display corrections 0.1.43

The user reported thin, damaged Julián/Filip plaques, an unwanted draft notice, untranslated Credits roles and inconsistent item capitalization in 0.1.42. Czech plaques now reuse the bold foreground glyphs and shadow tones of the user's original artwork; a textured patch replaces the whole English label, including its last shadow rows. The accent and F are composed in memory. English and Kevin keep their original images. The language dialog removes the notice and its unused catalog entry, retains radio behavior and shrinks to 487 × 200 with confirmation controls moved up 30 pixels. Removing the notice was explicitly requested and does not mark the translation complete.

Capitalization corrections cover 694 NAME entries. Common object, creature, ability and role labels start lowercase, including spells after `svitek:`; proper names, epithets and possessive adjectives retain capitals. This is a capitalization review, not a fresh semantic review of every name. All 163 Credits fragments were checked: 64 roles/headings were translated; author names, company/game titles, whitespace/page markers and licensing notices retain explicit exceptions. There are now 10,332 preserved, 4,464 reviewed and 4,227 draft game candidates, with 3,425 journal decisions. The complete audit still fails deliberately: 15,598 candidates lack current journal evidence, but no keys, source fingerprints, format markers or recorded decisions are invalid.

Linux Release, native Zig Windows and Linux ASan/LSan public CTest suites pass 9/9. Linux Release with voices and ASan/LSan without voices each pass two localization processes: 32 menu cases, 96 radio clicks, compact bounds/control positions, six rendered portrait plaques, active/queued status refresh, 16 file dialogs, 664 placards and 3,824 document spreads with zero reported overflow. Credits script 110 is now included explicitly rather than inferred from book objects; each process captures all 72 Credits spreads across the language/aspect/sidebar combinations. Selected Czech portrait, compact dialog and Credits captures were visually inspected. Both Linux classic processes pass original-save import and match the preceding pinned reference's two images, four checkpoints and all 30 original chunks in each of two saves. The reference was not rebuilt in this turn. Full Czech review, all story branch/layout combinations, native MSVC/macOS, manual hardware/audio checks and a full playthrough remain pending.

The same localization checks pass twice on native Windows with explicitly supplied voices and twice from the extracted complete package with bundled data/voice discovery. Each Windows process matches all 204 Linux captures and all six portrait pixel buffers exactly. The packaged English classic scenario also matches reference images, checkpoints and original save chunks. Recorded implementation evidence is in [`research/czech-display-0.1.43-validation.json`](../research/czech-display-0.1.43-validation.json). The source catalog and review journal contain no exported original corpus; screenshots, raw plaques, original strings and extracted fonts remain in `.cache/`.

The complete Windows preflight passes all eight startup, relocation, data-priority/error, explicit-override and original-save checks. Startup and the visible error window use native video; injected gameplay checks use dummy SDL video/audio. All 54 original files and older release files remain unchanged. The final ZIP includes the eight allowlisted DOS inputs, verified English voices and matching data-free sources. Package results are in [`research/windows-0.1.43-validation.json`](../research/windows-0.1.43-validation.json); final CRC/content/source auditing and SHA-256 records remain outside the embedded source ZIP.

## Windows test package 0.1.42

At the user's request, this complete Windows x64 test build packages the current Czech revision for verification before full translation acceptance. It includes the circular radio choices, owned active/queued status refresh and 2,568 recorded draft-review decisions. The 4,227 remaining draft entries, draft notice and 230-pixel language dialog are retained. This remains a development alpha.

The Zig Release build and public CTest suite pass 9/9, with C++ processes on the Windows host and Python checks on Linux. Two packaged localization processes discover bundled data and English voices without explicit paths. Each passes 32 menu cases, 96 radio clicks, active/queued status refresh, 16 file dialogs, 664 placard cases, 3,752 document spreads with zero measured overflow, restart and localized speech save/load. All 260 captures match the preceding Linux Release run byte for byte. The packaged English classic scenario matches the preceding implementation validation's fresh pinned reference: two images, four checkpoints and all 30 original chunks in each of two saves. The reference, Linux build and sanitizers were not rerun for this packaging-only turn.

All eight complete-package checks pass on Windows: version, native startup, relocation to a Unicode path with original-save import, bundled-data priority, damaged-data rejection, visible native error window, explicit data override and missing executable-resource source. Gameplay probes use dummy SDL video/audio; startup and the error window use native video. The ZIP includes eight verified DOS inputs, verified English voices and matching data-free sources. Original installation hashes and older release packages are preserved. Results are recorded in [`research/windows-0.1.42-validation.json`](../research/windows-0.1.42-validation.json); the final archive audit and checksums remain outside the embedded source archive. Full Czech review, complete story layout/branch coverage, MSVC/macOS confirmation, manual hardware/audio checks and a full playthrough remain pending.

## Windows package 0.1.41

The Windows x64 Release build includes the current localization implementation and remains a development alpha. Czech interface text is available through Options / Language, but the 6,795 draft story entries still require linguistic review. The full Czech localization acceptance plan is not complete.

The Zig build and all nine public CTest checks pass. C++ checks execute on the Windows host; Python checks execute on Linux. Two localization processes run from the extracted complete package using its bundled data and English voices, without explicit data or voice paths. Each passes 32 menu cases, 16 file dialogs, 664 placard cases and 3,756 document spreads with zero reported overflow, plus language persistence and localized speech save/load. The English classic package scenario matches two images, four simulation checkpoints and all 30 original chunks in each of two saves against the reference outputs generated during the preceding localization validation; the reference was not rebuilt again for packaging.

The package-validation harness now allows 300 seconds per process, matching the expanded integration budget. Its old 30-second limit stopped the first gameplay run. A later native-video run failed an injected-input document cursor assertion; automated gameplay probes now use dummy SDL video/audio to isolate desktop input. Clean startup and the visible damaged-data error window continue to use native Windows video. These fixture corrections do not change the engine binary. No new Linux or sanitizer runs were performed in this packaging turn; the preceding implementation checks are recorded below.

The final preflight passes all eight package checks: version, native startup, relocation to a Unicode path with an original-save import, bundled-data priority, rejection of damaged data, a native error window, an explicit data override and a missing executable-resource source. All eight bundled input files retain their hashes. All 54 original installation files verify unchanged, and the earlier 0.1.39 and 0.1.40 archives retain their checksums. The complete ZIP includes the verified English voice archive and matching data-free source ZIP. Archive auditing checks CRCs, the exact data/media allowlist, binary/SDL bytes, source exclusions and source-file bytes against the workspace. Results are recorded in [`research/windows-0.1.41-validation.json`](../research/windows-0.1.41-validation.json); final archive checksums remain alongside the local ZIP in `dist/`. Native MSVC/macOS confirmation, manual hardware/audio checks, full Czech review and a full playthrough remain pending.

## Czech completion progress (2026-10-11)

This section records the earlier 0.1.42 implementation checkpoint. The 0.1.43 corrections above supersede its current dialog description and catalog counts.

The requested full Czech completion is **not accepted yet**. The user subsequently requested a Windows test build of this checkpoint for verification; that package does not imply completion acceptance. Revision has checked 2,568 of the original draft entries against the local original-text export, correcting omitted sentences, mistranslated names, merchant choices, transport, training and document fragments. Each decision is bound to source and translation fingerprints in [`localization/review.json`](../localization/review.json). The catalog currently has 10,396 preserved, 4,400 reviewed and 4,227 draft entries. There are no missing keys, invalid source fingerprints or changed format markers. The stronger audit also requires current review decisions for previously reviewed and preserved entries; 16,455 candidates still lack that evidence. It exits 1. A status-only change cannot satisfy this gate.

Language choices now use bitmap-rendered circular gold/brown radios. Circle and label clicks select exactly one language; repeated selection cannot clear it. E/C, Enter/Escape and deferred application after Options are retained. The integration exercises 96 radio clicks per process across all aspect/sidebar/Options variants. Active and queued status notifications own their keys, original strings, integer arguments and copied name/string arguments; both are rebuilt after language changes. No `va_list`, script-resource pointer or object pointer survives enqueue. Status fonts switch with their text. Speech capture and `NLOC` are unchanged.

Linux Release, Linux ASan/LSan and Zig Windows x64 builds and their public CTest suites pass 9/9. The revised localization scenario passes two processes each on Linux with voices, Linux ASan/LSan without voices and native Windows with voices. Each process checks 32 menu cases, 96 radio clicks, 16 file dialogs, 664 placard cases and 3,752 document spreads with zero measured overflow. All 130 captures in each of the two Windows processes match Linux byte for byte. Both Linux Release classic processes match the rebuilt and freshly run pinned reference's two game images, four simulation checkpoints and all 30 original chunks in each of two saves. These checks use dummy SDL backends and injected input.

The dialog retains the draft notice and its original 230-pixel height until review and layout acceptance are complete. The compact 200-pixel dialog, warning/catalog-item removal and full story substitution/layout coverage remain pending. Existing release archives are retained. The pre-packaging implementation checkpoint and remaining checks are recorded in [`research/czech-completion-progress.json`](../research/czech-completion-progress.json). Automated scenarios and selected screenshot inspection do not constitute a full Czech linguistic review or playthrough. Development-alpha status is retained.

Both ASan/LSan classic processes also pass and match the same reference images, checkpoints and original save chunks. Final verification matches the before-run hashes of all 54 original installation files.

## Czech localization (work in progress)

This section records the earlier 0.1.41 checkpoint; the completion-progress section above supersedes its catalog counts and queued-status limitation.

Checks from 2026-10-11 are recorded in [`research/localization-validation.json`](../research/localization-validation.json). **The complete Czech localization plan is not finished.** The language service, Options modal, configuration, display hooks, fonts and captured-speech saves are implemented. The Language dialog identifies Czech story text as a working translation. All 208 native UI entries are reviewed. The 19,023 exported game candidates have no missing keys or invalid fingerprints/markers, with 9,835 explicitly preserved, 2,393 reviewed and **6,795 drafts**. The audit exits 1 and reports `complete=false`, deliberately blocking a claim of full Czech release readiness. Generated story drafts still need substantial editing for meaning, names, grammar and terminology; structural coverage is not linguistic acceptance.

Linux Release, Linux ASan and Zig Windows x64 builds pass. Public CTest passes **9/9** on Linux, native Windows and Linux ASan/LSan. Synthetic checks cover catalog offsets, duplicate keys, encoding, marker ordering, draft gating, missing/stale fallbacks, Czech plural forms, font copies/diacritics, unsigned glyph indexing and valid/invalid optional localization saves. LeakSanitizer runs outside the sandbox so it can inspect worker threads. Windows C++ tests execute on the native Windows host; Python catalog/package tests execute on Linux. Native MSVC/macOS and remote CI have not been verified for this change.

The final localization scenario passes two processes each on Linux with the verified CD voice archive, Linux without it, Linux ASan/LSan with it, and native Windows with it. Each process checks 32 Options/Language/Hot Keys cases spanning two aspect ratios, two sidebar layouts, both Options variants, both source languages and Apply/Cancel. It additionally opens and cancels 16 Save/Load dialogs, measures 664 placard cases, checks a real message modal, and executes 184 distinct document script/appearance pairs in both languages and all four display/sidebar combinations, rendering **3,756 page spreads**. The 83 unformatted strings from the 86-entry sign table are measured; its three formatted placeholders require their actual script contexts. These runs report zero text overflow. Restart uses the previous process's Czech configuration with subtitles subsequently turned off, confirming persistence without forced re-enabling. English CD recordings remain queued; subtitle on/off and missing recording fallback pass. All **130 corresponding PPM captures per process** match Linux and Windows byte for byte.

Speech save checks use one active choice and one inactive utterance. `SPCH` retains canonical English bytes; `NLOC` retains Czech display text bound by ordinal/hash. After changing global language to English and loading, both saved utterances retain Czech and the global preference stays English. A save without localization metadata loads in English. The fixture verifies choice count and a second save/load round trip. Validation rejects malformed hashes, ordinals, NULs and changed choices before game-state cleanup. The final block position uses the localized height; capacities and pixel bounds are checked without shrinking or clipping text. ASan/LSan exposed and verified fixes for signed high-byte glyph metric indexing and cached speech-image ownership during restoration.

Linux classic and widescreen integrations pass two processes each with the existing movement, inventory, save/load, original-save import and UI regressions. The pinned reference was rebuilt and rerun in a fresh output directory. Both classic processes match its two images, four checkpoints and all 30 original chunks in each of two saves. The last source-only probe expansion does not alter the normal gameplay path. All 54 original files match before and after the integrations. Original strings, extracted fonts, saves and screenshots remain in `.cache/`; a source ZIP exclusion check confirms that original data, saves, screenshots and development outputs are absent. No release ZIP was published or older package replaced.

Visual review covered selected Czech Options, Language, Hot Keys, Save/Load, speech and book captures. It led to shortened sign wording and edits to a displayed diary; it is not a review of every Czech screen or the whole narrative. Runtime checks catch overflow when text is assembled, but all reachable story dialogue combinations and quest-dependent document branches have not been exercised. Queued status notifications currently finish using their already formatted text; dynamic portrait state, held/hover text, initials and name plaques refresh after a switch. Rebuilding queued notifications in the new language remains outside the completed refresh work. Manual hardware input/audio checks, macOS, a full linguistic review and a complete playthrough remain pending. **Development-alpha status is retained.** See the [catalog workflow and draft provenance](../localization/README.md).

A first Windows run with save output on the WSL UNC filesystem encountered an access-denied rename. The final Windows fixture stores saves and captures in local Windows TEMP and copies results back to `.cache/`; it passes. This is not evidence that all UNC save locations are supported.

## Completed checks

| Area | Result and scope |
|---|---|
| Original installation | All 54 files match their baseline SHA-256 hashes, including after integration tests. |
| HRES | All six local archives inventoried; table and internal-resource bounds checked. Synthetic malformed archives are rejected. |
| DOS executable | Exact supported SHA-256 checked; unknown executables are rejected with expected and actual hashes. |
| Extraction | 23 resources, including six fonts. C++ and independent Python implementations produce identical 340,358-byte packs and identical manifests. |
| Public tests | 5/5 CTest tests: runtime, the data tool's six cases, the complete-package tool's eight cases, CLI help and version. Runtime checks cover streams, SHA-256, saves, RNG, mouse mapping after resizing, finite PCM looping and bundled-data discovery, including SDL's trailing path separator. The updated runtime test also passes as a native Windows process. |
| Startup and controls | New game, moving Julian, selecting Phillip, saving, switching characters and restoring the saved world. Automated input reaches the original game handlers. |
| New saves | Loading restores the actor, coordinates and exact RNG state. All 30 original chunks in both compared saves are byte-for-byte identical to the reference. |
| Original save | A copy of this installation's `999.SAV` loads from slot 2. The original file is not overwritten. |
| Image and simulation | Two complete RGB screens are byte-for-byte identical to the reference; four state checkpoints have matching actors, coordinates and RNG. |
| Audio | XMIDI/Miles/OPL music and the `CLK1` effect produce nonzero samples. Integration run: 276,278 music samples and 8,322 effect samples. This does not replace listening on an actual audio device. |
| Window | Native Windows checks pass for fullscreen startup without a title bar, full 1920 × 1080 monitor coverage including the taskbar area, Alt+Enter in both directions, held-key repeat suppression, right Alt plus keypad Enter and preservation of a 900 × 650 window. C++ mouse-coordinate checks pass with native Windows graphics at 640 × 480 and in a 1280 × 720 letterboxed window after fullscreen/windowed transitions. The shortcut is consumed before game input; ordinary Enter remains available. Earlier startup also passed in a real X11 window. |
| Stability | A deterministic run of 10,000 game steps, including saving and loading. This is a limited scenario in the starting area, not extended gameplay through the entire game. |
| Memory | AddressSanitizer and LeakSanitizer checks; leaks fixed in motion-task cancellation, pathfinding, world loading and resource cleanup. |
| Missing media | All local runs use the profile without voice data or videos. The Speech Text preference can be toggled; unvoiced dialogue and its choices remain visible. |
| Windows startup | Version 0.1.4 runs on Windows NT 10.0.26200.0 with native video/audio backends. A complete ZIP opens the game without a data path or folder picker, from an unrelated working directory and after relocation into a path containing spaces and Unicode characters. Bundled data wins over remembered paths; an explicit path overrides it. Damaged archives and missing resource sources report errors, with a visible dialog for interactive startup. |
| Packages | Complete and engine-only Windows x64 packages bundle SDL and licences. Complete packages include exactly eight verified game inputs, unchanged after testing. Source packages exclude original game data. Movement/save/load, original-save import and full reference parity pass on the actual Windows host. Native Windows/macOS CI has not been run remotely. |

Machine-readable results are in [`research/validation.json`](../research/validation.json). Baseline installation checksums are in [`research/original-files.json`](../research/original-files.json). Game images, saves and extracted graphics remain in development output directories and are excluded from the source package.

Windows cross-build details and the distinction between Wine checks and native Windows testing are documented in [Windows build and validation](windows-build.md). Earlier Wine results are in [`research/windows-build.json`](../research/windows-build.json); actual Windows results for 0.1.1 are in [`research/windows-host-validation.json`](../research/windows-host-validation.json).

Complete-package results for 0.1.2 are in [`research/windows-complete-validation.json`](../research/windows-complete-validation.json). The reproducible Windows test script uses isolated save directories, without `--data-dir` for automatic-startup scenarios. It intentionally damages and restores only a temporary extracted copy when exercising error handling.

Native Windows window-state results for 0.1.3 are in [`research/windows-window-validation.json`](../research/windows-window-validation.json). The desktop test uses keyboard messages scoped to its own game HWND, with raw keyboard input disabled for that test process. The separate C++ runtime test runs with native Windows video/audio backends.

Native Windows fullscreen results for 0.1.4 are in [`research/windows-fullscreen-validation.json`](../research/windows-fullscreen-validation.json). The test verifies caption removal, physical monitor bounds and that the game owns points in the taskbar area while active. It activates only its own test window and removes its temporary activation override before fullscreen assertions. The complete-package regression scenario and reference comparisons also passed again.

Numeric keypad regression results are in [`research/keypad-validation.json`](../research/keypad-validation.json). SDL keypad digits now share the ordinary number controls. Public runtime checks cover top-row `1`–`3` and keypad `0`–`9`; the integration scenario sends keypad `1`, `2` and `3` through SDL and verifies all three brother selections. Linux and native Windows runs passed with dummy video/audio backends, including reference image, checkpoint and save-chunk parity. These are automated input checks, not a manual hardware-keyboard test.

Hot Keys and music-toggle results for 0.1.6 are in [`research/hotkeys-validation.json`](../research/hotkeys-validation.json). Both Options layouts passed six repeated help openings each, alternating H/Esc with mouse/Close, while checking modal focus, settings, actor state and RNG. Gameplay shortcuts are blocked inside the overview. The M scenario verifies muted music, audible effect samples, preserved volume and successful unmuting. All five public tests, Linux integration, AddressSanitizer/LeakSanitizer and the packaged native Windows scenario passed. Windows used dummy SDL backends; the pre-game layout was exercised from the integration harness. Reference screens, four checkpoints and all 30 original chunks in each compared save remain unchanged. Six new UI captures stay under `.cache/integration-hotkeys-016-final/output/`.

Options regression results for 0.1.7 are in [`research/options-validation.json`](../research/options-validation.json). Empty Load closes safely without restarting; malformed saves are omitted. The scenario creates a named save through the actual Save menu, cancels one Load opening, then loads it after changing the selected brother and verifies restoration. Speech Text stays visibly checked and read-only. The original IMPO field identifies credits script 110; the credits book opens repeatedly, changes pages and closes through the bookmark or Escape. Nested dialogs restore Options modal focus. All five public tests, Linux integration, AddressSanitizer/LeakSanitizer and packaged native Windows execution passed. The six new UI screens match between Linux and Windows; existing reference images, checkpoints and original save chunks remain identical. New captures are under `.cache/integration-options-017-final/output/`. SDL dummy backends were used.

Speech Text regression results for 0.1.8 are in [`research/speech-validation.json`](../research/speech-validation.json). Mouse input toggles the original checkbox in both Options layouts, repeated reopening preserves it, and a second process loads the unchecked preference. Volume synchronization and M do not reset it. Dialogue with no voice samples or missing sample references renders identical text and choices with the checkbox checked or unchecked. Space dismisses plain dialogue; choices wait for input beyond the reading deadline and mouse selection continues the scenario. The new dialogue checks exposed a completed-speech allocation leak, fixed by deleting tasks after unlinking. All five public tests, two-process Linux integration, AddressSanitizer/LeakSanitizer and two-process packaged native Windows execution passed. Reference images, four checkpoints and all 30 original chunks in both compared saves remain identical. Six new UI captures match between Linux and Windows and stay under `.cache/integration-speech-018-final/output/`. These automated checks use SDL dummy video/audio backends; they do not establish a complete playthrough or device-audio quality.

Document cursor regression results for 0.1.9 are in [`research/cursor-validation.json`](../research/cursor-validation.json). A synthetic public test reproduces the old same-address bitmap refresh failure and passes with the fix. Each integration process exercises eight credits-book openings, four scroll openings and four parchment openings across both Options layouts. Exact displayed pixels and hotspots are checked during hover, dragging, release, stationary-pointer opening and closing without further mouse movement. Mouse navigation preserves the first and last spread limits, and closing restores Options focus and settings. All five public tests, two-process Linux integration, AddressSanitizer/LeakSanitizer and two-process packaged native Windows execution passed. Ten cursor-inclusive captures match between Linux and Windows and remain under `.cache/integration-cursor-019-v1/output/`; original reference captures, checkpoints and all compared save chunks remain identical. The existing page-break terminator fix and final-credits-text regression are preserved. SDL dummy video/audio backends were used.

Mouse-wheel regression results for 0.1.10 are in [`research/wheel-validation.json`](../research/wheel-validation.json). Public checks cover normal/flipped direction, fractional deltas and fullscreen/window/letterbox coordinate mapping. SDL wheel input in both vertical document appearances produces pages identical to arrow-key and mouse-click navigation. Integration covers multiple notches, first/last limits, outside and close-control input, horizontal-only input and reopening with a partial notch pending. Books, Credits, Options and Hot Keys ignore wheel input. The longer document tests permit the existing timed ambient sounds to advance RNG; their original behavior remains intact. All five public tests, two-process Linux integration, AddressSanitizer/LeakSanitizer and two-process packaged native Windows execution passed. Eight new page captures match Linux and Windows and remain under `.cache/integration-wheel-010-v3/output/`. Reference images, checkpoints and original save chunks remain identical. SDL dummy backends and injected input were used; no physical wheel or trackpad test is claimed.

Container Escape regression results for 0.1.11 are in [`research/container-escape-validation.json`](../research/container-escape-validation.json). Each integration process repeatedly opens and closes an original-data physical Sack and a mental container twelve times, cycling through Ideas, Skills and Memories. Escape closes the frontmost container before the underlying one, even with the pointer outside or after clicking the game background. O opens Options above the physical container; modal Escape leaves that container open. Escape opens Options once all containers are closed. Original object open flags, cleanup, actor coordinates, party flags and settings are checked. All five public tests, two-process Linux integration, ASan/LSan and two-process packaged native Windows execution passed. Both new captures match across Linux and Windows and remain under `.cache/integration-container-011-v6/output/`. Reference images, checkpoints and original save chunks remain identical. These automated checks use SDL dummy backends; no new manual hardware test or full playthrough is claimed.

Checksums of the compared PPM screens:

```text
initial.ppm     d4d6934ddd00ae559deac10d7f2fbc0472a59ac4e8c25f490c053daa0147a28c
controlled.ppm  89363eb8d556ceda731f7feabb4754d48301114312d8c6eccaf4b318d098991e
```

Map shortcut results for 0.1.12 are in [`research/map-shortcut-validation.json`](../research/map-shortcut-validation.json). Each integration process opens twelve maps, checking all three brothers against inventory double-click, direct inventory, closed and nested bags, transfer between brothers and first-map iterator order. The original script arguments, selected position/world, explored-area mode, inventory and modal settings are checked. Escape and the original close button restore the parent; Escape over an open physical Sack closes only the map. Missing, ground and other-brother maps, Ctrl/Alt, UI locks, held objects, dragging, Options and choice dialogue are covered. All five public tests, two-process Linux integration, ASan/LSan and two-process packaged native Windows execution passed. Nine map/help captures match across those backends in each corresponding process run and remain under `.cache/integration-map-012-final/`. Reference images, four checkpoints and all compared original save chunks remain identical. SDL dummy backends and injected input were used; all three original-save actors are in the same world, and a full playthrough remains pending.

Options layout results for 0.1.14 are in [`research/options-layout-validation.json`](../research/options-layout-validation.json). Widescreen now sits below Night, aligned with Auto-Wield Weapon, with the original 18 × 17 checkbox bounds and a 3-pixel label gap. Options returns to 487 × 263 at its previous vertical position. Each integration process checks five checkbox clicks in each of 17 openings, including right, bottom and bottom-right pixels, and compares both states for stale pixels. Both Options variants and display modes pass on Linux and native Windows with dummy SDL backends. All 26 corresponding captures match across the two backends. Release builds, both CTest suites (5/5 each), classic integrations and original reference comparisons passed; all 54 original files remain unchanged. Windows C++ CTest cases run through PowerShell, while portable Python cases run on the Linux host. This UI correction did not rerun ASan/LSan or manual desktop checks.

Window-sizing and exploration results for 0.1.15 are in [`research/window-map-validation.json`](../research/window-map-validation.json). Automatic window sizes follow the current framebuffer: 640 × 480 or 854 × 480. Public tests cover cold startup, both transition directions in fullscreen and windowed mode, desktop-constrained automatic sizes, preservation of a manual 900 × 650 size and position, mouse/wheel mapping, letterboxing and shortcut repeats. The same C++ runtime suite passed with the actual native Windows video backend, including maximization as the first user size override and restoration afterward. Audio was dummy; input was injected.

The isolated exploration fixture uses separated positions for all three brothers, tests five metatile phases including a boundary crossing, and checks a second world. Each process compares 16 visited-bit footprints between display modes and opens 14 map dialogs. All seven corresponding opaque map interiors match across ratios. Exploration remains shared per world with the original two-metatile radius and corner exclusion. None of the 30 centered ground-plane viewport samples per process extends beyond revealed metatiles; this includes 1,348,200 samples in the new side bands. Camera panning, terrain occlusion and elevated views are outside that coverage measurement; the reveal radius is not increased. The checkpoint restores every brother's position/world, selected actor, all visited bits and RNG. The saved `AMAP` and `NRNG` chunks also match before and after restoration.

Linux and native Windows Release builds, both CTest suites (5/5 each), two-process widescreen scenarios and classic integrations passed. All 54 corresponding wide/Options/exploration captures match between Linux and Windows. Both classic comparisons match the existing pinned reference's two screens, four checkpoints and all 30 original chunks in each compared save. ASan/LSan passed both widescreen processes outside the sandbox after its thread-inspection restriction blocked the initial leak check. All 54 original files remain unchanged. The Windows integration uses the complete 0.1.15 package with exactly eight verified game inputs and automatic bundled-data discovery. Gameplay integrations use dummy SDL backends; only the separate Windows runtime check uses native video. A full playthrough, new Linux desktop checks and macOS execution remain pending.

Button redraw results for 0.1.16 are in [`research/button-redraw-validation.json`](../research/button-redraw-validation.json). Compressed buttons now use the inherited panel rectangle throughout drawing, hit testing, invalidation and cursor restoration. A public synthetic test fails against the old implementation and passes with the correction for both compressed-button classes after repeated translations. The original artwork, selection rules, configuration and save format are unchanged.

Each widescreen integration process checks all three brothers through Center On clicks and numeric keys, in both ratios and both panel types, across two repetitions. It compares normally updated full button rectangles with a subsequent full redraw in 200 checks, including 48 selections, 96 aggression/banding toggles and 48 portrait changes. The 24 new captures per process are taken before the forced redraw; selected and deselected opaque Center On images match across layouts and input methods. Fixture state and RNG are restored afterward.

Linux and native Windows Release builds, both CTest suites (5/5 each), two-process widescreen integrations and classic scenarios passed. All 51 corresponding PPM captures per widescreen process match between Linux and Windows. Both classic comparisons match the existing pinned reference artifacts: two screens, four checkpoints and all 30 original chunks in each of two saves. The reference was not rebuilt or rerun for this correction. All 54 original files remain unchanged. Windows uses the complete 0.1.16 package and automatic bundled-data discovery; gameplay scenarios use dummy SDL backends. The separate Windows runtime suite also passes with native Windows video and dummy audio. ASan/LSan, manual hardware input, macOS and a full playthrough were not rerun for this correction.

The captures also confirm a separate existing widescreen limitation: loading a save can recreate the ready-inventory slots at their classic horizontal coordinates. The same displacement is present in the recorded 0.1.15 `wide-final.ppm`; the 0.1.16 button-state correction does not change that container-layout path. Active-coordinate construction in 0.1.17 fixes this displacement.

Optional sidebar results for 0.1.17 are in [`research/sidebar-layout-validation.json`](../research/sidebar-layout-validation.json). **New layout** defaults to off and persists in `config.ini`. It moves the original three-part mental control beside HP as a compact 28 × 27 nearest-neighbour icon and shows the displayed brother's carried Gold Coin total in its former 44 × 43 bottom-row position. HP shifts 19 pixels right; other controls and inventory rows keep their positions. The change applies after Options closes in both display modes. Ready-container construction now also applies the active sidebar offset after loading.

Each integration process checks 13 Options openings across both variants and ratios, original-panel pixel restoration after disabling, all three relocated mental click regions for all three brothers (18 clicks), and 12 live gold/pixel checks. The isolated fixture checks stack quantities above 65535, nested closed bags, jewellery exclusion, transfers between brothers, save/load and restored inventory. All inventory object bytes match after restoration except the original sight-cache counters; 27 chunks including `NRNG` remain identical. The original loader refreshes clock/fade timestamps and sight/animation counters, so this fixture does not claim byte-identical restoration of every chunk. The separate classic comparison still matches all 30 original chunks in each of two saves.

Linux and native Windows Release builds, both CTest suites (5/5 each), two-process widescreen scenarios and classic integrations passed. The pinned reference was rebuilt and rerun; both platforms match its two screens, four checkpoints and all compared save chunks. All 65 corresponding PPM captures per widescreen process match Linux and Windows, including six new sidebar screens and eight Options states. The second process starts with the new preference enabled. ASan/LSan passes both final widescreen processes outside the sandbox after its thread-inspection restriction blocked the initial leak check. All 54 original files remain unchanged.

The final Windows package scenario runs in an isolated local Windows TEMP directory and exports its results to `.cache/layout-017-local-windows-validation`. An earlier run on the WSL shared filesystem failed during temporary-save replacement with Access denied; it is not counted as passing. The successful run checks automatic bundled-data discovery and eight unchanged inputs. Gameplay tests use dummy SDL backends; the separate Windows runtime suite uses native video and dummy audio. Manual hardware input, macOS, remote CI and a complete playthrough remain pending. The compact control and unusually large fitted gold text still warrant user review at the chosen display scale.

Group-sidebar results for 0.1.18 are in [`research/group-sidebar-validation.json`](../research/group-sidebar-validation.json). **New layout** now adds the compact Ideas/Spells/Skills control beside every brother's HP in group view. Clicking a row selects that brother through the original selection path and opens the chosen category without leaving group view. Hidden mental windows receive the requested category before deferred reopening. Individual gold uses the original 25+ coin-pile sprite and prototype palette translation above the existing exact number, including at zero. No game objects are created for the icon; configuration and save formats remain unchanged.

Each integration process checks 102 mental category clicks (54 in group view), 102 immediate released-state redraws, 90 pressed-state redraws and 90 rendered tooltip comparisons. Both corners of every category are exercised for all brothers, panels and display modes. Existing-window reuse, hidden-window reopening, Tab, both Options variants, original-panel restoration, nested closed bags, transfers, quantities above 65535, zero balances, save/load and remembered startup preferences pass. Mental windows retain their original positions and may cover lower group controls; the reuse fixture moves them aside with the same partial redraw used by dragging.

Linux and native Windows Release builds and both CTest suites pass (5/5 each). Two-process widescreen scenarios, classic integrations and ASan/LSan pass. All 87 corresponding PPM captures per widescreen process match between Linux and Windows. The rebuilt and rerun pinned reference matches default 4:3 screenshots, four checkpoints and all 30 original chunks in each of two compared saves on both platforms. The isolated inventory fixture retains the 0.1.17 restoration checks: 27 chunks including `NRNG` match, and object records match except original sight-cache counters. All 54 original files remain unchanged.

Windows checks use a complete package in isolated local Windows TEMP with automatic bundled-data discovery and exactly eight verified inputs. The separate runtime suite passes with native Windows video and dummy audio; gameplay uses dummy SDL backends and injected input. ASan/LSan runs outside the sandbox to permit thread inspection. Manual hardware input, macOS, remote CI and a full playthrough remain pending; development-alpha status is retained.

Sidebar-grid results for 0.1.19 are in [`research/sidebar-grid-validation.json`](../research/sidebar-grid-validation.json). **New layout** gives all six controls beside each portrait identical 28 × 27 bounds, five-pixel gaps, columns at x=559/592 and rows at y=22/54/86. Group rows add 150 pixels and widescreen adds 214 pixels horizontally. HP composites its original star and frame before nearest-neighbour scaling; the compact control owns the hit and redraw bounds. The individual 44 × 43 coin field now uses a four-pixel original gold decoration, warm pale fill and dark brown number. Its icon fits 36 × 17 and its number fits 36 × 14 pixels without crossing the border. Disabling the option restores the original panels exactly.

Each final integration process passes 72 cell-geometry checks, 288 corner/gap hit checks and 288 rendered corner-tooltip comparisons across every brother, panel and display mode. Sixty HP changes and 144 actual corner press/release updates match subsequent full redraws. The existing 102 mental category/reuse clicks, 90 pressed-state checks, 14 gold checks and 13 Options openings also pass. Gold fixtures cover zero, ordinary and five-digit totals above 65535, nested closed bags, transfers, switching brothers and save/load; they do not cover every possible large digit count. Repeated option changes and Tab restore the original panel pixels, and the next process restores the saved preference.

Linux and Windows Release builds and both CTest suites pass (5/5 each). The Windows C++/CLI cases execute on native Windows; portable Python cases run on Linux. Two-process widescreen scenarios, classic integrations and ASan/LSan pass. All 87 corresponding PPM captures per process match Linux and Windows. The pinned reference was rebuilt and rerun; both platforms match two default 4:3 screenshots, four checkpoints and all 30 original chunks in each of two saves. All 54 original files remain unchanged. Windows gameplay checks use the complete 0.1.19 preflight package in isolated local Windows TEMP, automatic bundled-data discovery and eight verified inputs. The final archives retain the same validated executable and data. Separate runtime checks pass with the native Windows video backend; gameplay uses dummy video/audio and injected input. ASan/LSan runs outside the sandbox for thread inspection. Manual hardware input, macOS, remote CI and a complete playthrough remain pending; development-alpha status is retained.

Coin-medallion results for 0.1.20 are in [`research/coin-medallion-validation.json`](../research/coin-medallion-validation.json). The individual **New layout** counter retains the full original circular CONT/GJB0 bezel and gold corners instead of replacing the inset with a pale square. Only the symbol-bearing interior spans are replaced, using bronze palette shades 48/49/50. The original coin pile fits 25 × 12 pixels inside the medallion, and the light gold number fits 23 × 14 pixels below it. The 44 × 43 field and the surrounding grid keep their positions. Its original cursor-text tooltip shows `Gold: <exact total>`, updates under a stationary pointer after inventory changes, clears on leave and has no click action. It is inactive outside individual New layout.

Each final integration process passes 86 rendered gold-tooltip comparisons covering all corners, zero and five-digit balances, brother changes, save/load, stationary inventory changes and clearing on leave. Ten inactive-panel checks and two passive clicks pass, along with all existing sidebar, HP, mental-control, currency and preference checks. Six new full-screen captures include the actual cursor bitmap and tooltip placement; ordinary parity captures still exclude the separately presented cursor.

Linux and Windows Release builds, both CTest suites (5/5 each), two-process widescreen integrations, classic integrations and ASan/LSan pass. All 93 corresponding captures per widescreen process match between Linux and Windows. The rebuilt and rerun pinned reference matches both default 4:3 screenshots, four checkpoints and all 30 original chunks in each of two compared saves on both platforms. All 54 original files remain unchanged. Windows gameplay tests run the complete 0.1.20 preflight ZIP in isolated local Windows TEMP with automatic data discovery and eight unchanged inputs; final packages retain the validated executable and data. Separate runtime tests pass with native Windows video; gameplay uses dummy video/audio and injected input. The source and engine packages exclude original data and captures. ASan/LSan runs outside the sandbox for thread inspection. Manual hardware input, macOS, remote CI, every possible fitted digit width and a complete playthrough remain unverified; development-alpha status is retained.

Mental-window placement results for 0.1.21 are in [`research/mental-window-validation.json`](../research/mental-window-validation.json). Default Ideas/Spells/Skills windows open at (478,114), 158 × 215 in classic mode and at (692,114) in widescreen, preserving the original inset over the right sidebar. Construction recognizes complete default rectangles saved in either mode and uses the active sidebar offset; other remembered rectangles remain unchanged. Visible windows retain the existing display-transition and screen-clamping rules. No configuration or save fields are added.

Each final widescreen process checks 84 fresh window positions, 18 remembered-position/category-reuse cases and 12 original node-serialization round trips covering both stored defaults and a custom position. All brothers and categories are exercised in group and individual panels, in both modes. Twelve new captures verify the six classic/wide window pairs pixel for pixel after the horizontal offset. Existing mental-control, HP, currency, layout-toggle, save/load and preference checks also pass.

Linux and Windows Release builds, both CTest suites (5/5 each), two-process widescreen integrations, classic integrations and ASan/LSan pass. All 105 corresponding captures per widescreen process match between Linux and Windows. The rebuilt and rerun pinned reference matches two default 4:3 screenshots, four checkpoints and all 30 original chunks in each of two compared saves on both platforms. All 54 original files remain unchanged. Packaged Windows gameplay runs in isolated local Windows TEMP with bundled-data discovery and eight unchanged inputs; separate runtime checks pass with native Windows video. Gameplay uses dummy video/audio and injected input. Final Windows packages retain the validated executable; matching sources are provided separately. Development-alpha status is retained. Manual hardware input, macOS, remote CI and a complete playthrough remain unverified.

Carry-footer results for 0.1.22 are in [`research/carry-footer-validation.json`](../research/carry-footer-validation.json). In individual **New layout**, gold, weight and volume form a continuous 133 × 43 strip at (486,265), with medallions spaced 45 pixels apart. The gold control extends to 45 × 43 and directly meets the original weight/volume field. Both internal joints use the original CONT/GJB0 artwork; only the ready-panel frame's outer left border changes. The original weight/volume pie positions and hit regions, container-window frames, gold artwork, counting and tooltips remain unchanged. Disabling New layout restores the exact original panel pixels.

Each final widescreen process passes 14 full-footer immediate-versus-full-redraw checks and 14 comparisons between the two 16 × 40 internal-joint regions, across both modes, all brothers, zero and large totals, transfers and save/load. The source's transparent top row and two bottom rows retain the underlying sidebar texture and are excluded from joint pixel equivalence. Both corners of the original weight/volume pie hit regions and all four corners of the gold hover field pass. Existing mental, grid, HP, currency and preference checks also pass.

Linux and Windows Release builds, both CTest suites (5/5 each), two-process widescreen integrations, classic integrations and ASan/LSan pass. All 105 corresponding captures per widescreen process match between Linux and Windows. The rebuilt and rerun pinned reference matches two default 4:3 screenshots, four checkpoints and all 30 original chunks in each of two compared saves on both platforms. All 54 original files remain unchanged. Windows tests use the complete preflight ZIP in isolated local Windows TEMP, automatic bundled-data discovery and eight unchanged inputs. Gameplay uses dummy video/audio and injected input; separate runtime checks pass with native Windows video. Final engine and complete ZIPs retain the validated executable, and matching sources and checksums are supplied. Previous packages and development-alpha status are retained. Manual hardware input, macOS, remote CI and a complete playthrough remain unverified.

Window-tooltip results for 0.1.23 are in [`research/window-tooltip-validation.json`](../research/window-tooltip-validation.json). Window closure now sends pointer leave while the hovered control is alive, before removing the window and mouse/focus references. The original inventory handler clears its visible text, mouse-in-view flag, cached object text, picked object and quantity. This prevents the delayed text timer from reviving a tooltip after Escape. Keyboard and mouse closure use the shared lifecycle; active controls deactivate once, and the existing drag-close guard remains ahead of cleanup.

The public synthetic regression fails against the previous close implementation and passes on Linux and Windows. It checks leave flags and a live window during the callback, cleared tooltip and focus, single deactivation and idempotent repeated closure. Each widescreen process checks 84 stationary-pointer mental-window closures across all brothers, categories, panels and ratios; 54 hover real inventory items, and empty categories use the original category-selector tooltip. Twenty-four new captures include the actual cursor before and after closure. The classic scenario checks 12 physical-inventory hover closures per process and verifies that delayed hover state is cleared.

Linux and Windows Release builds, both CTest suites (5/5 each), two-process widescreen scenarios, classic integrations and both classic/widescreen ASan/LSan scenarios pass. All 129 corresponding captures per widescreen process match between Linux and Windows. The rebuilt and rerun pinned reference matches two default 4:3 screenshots, four checkpoints and all 30 original chunks in each of two compared saves on both platforms. All 54 original files remain unchanged. Windows tests use a complete preflight ZIP in isolated local Windows TEMP with automatic bundled-data discovery and eight unchanged inputs. Gameplay uses dummy backends and injected events; separate runtime checks pass with native Windows video. Final Windows ZIPs retain the validated executable; matching sources and checksums are supplied, preserving older packages and development-alpha status. Manual hardware input, macOS, remote CI and a complete playthrough remain unverified.

Container-carrier results for 0.1.24 are in [`research/container-owner-validation.json`](../research/container-owner-validation.json). Open physical containers identify their actual carrier with a 13 × 13 original-palette gemstone and a passive English tooltip, independently of New layout and display mode. Nested possession follows the outer bag; ground and non-player containers have no marker. Saved window associations, character selection, configuration and save formats are unchanged. Large original container icons retain their pixels and use their actual bounds for partial redraws.

Each owner fixture checks all three brothers, four frame variants and four mode/layout combinations. It passes 176 immediate-versus-full-window redraw comparisons, 552 tooltip checks, 256 inside/outside edge checks, 280 transfers, 32 neutral-carrier cases, 16 Escape closures and four save/load cases. The pointer stays over the marker during outer-bag transfers and neutral transitions. Passive clicking, hide/reopen, moved window coordinates and checkpoint restoration are also covered. Forty-eight new captures include the actual cursor and tooltip. Frame variants use the same original-data container prototype; fixture movement uses the original setExtent path rather than a manual drag.

Linux and Windows Release builds and both CTest suites pass (5/5 each). Linux classic and widescreen scenarios each pass in two processes; packaged native Windows passes two widescreen processes and one classic process, plus separate dummy/native-video runtime checks. All 177 corresponding widescreen captures per process match across platforms. Classic and widescreen ASan/LSan scenarios each pass in two Linux processes. The rebuilt and rerun reference matches two default screenshots, four checkpoints and all 30 original chunks in each of two saves on both platforms. All 54 original files and the eight bundled inputs remain unchanged. Gameplay uses dummy video/audio with injected events; manual hardware input, macOS, remote CI and a complete playthrough remain unverified. Development-alpha status is retained.

Container-plaque results for 0.1.25 are in [`research/container-owner-plaque-validation.json`](../research/container-owner-plaque-validation.json). The carrier marker is now a 33 × 15 colored plaque with a gold rim and a pale J/P/K in the original ThinFix8 font. A clean text stamp isolates the initials from inventory quantity styles, keeping partial and full redraws identical. All 48 owner captures check visible, distinct initials across both display modes, both sidebar layouts and all four decorations. The existing owner fixture again passes its 176 redraw comparisons, 552 tooltip checks, 256 edge checks, transfers, neutral-carrier cases, Escape cleanup and save/load checks per process.

Linux and Windows Release builds and both CTest suites pass (5/5 each). Linux classic and widescreen scenarios each pass in two processes; the packaged native Windows build passes two widescreen processes and one classic process. All 177 corresponding widescreen captures per process match between platforms. Classic and widescreen ASan/LSan scenarios each pass in two Linux processes. The rebuilt and rerun reference matches two default 4:3 screenshots, four checkpoints and all 30 original chunks in each of two saves on both platforms. All 54 original files and eight bundled inputs remain unchanged. Separate runtime checks pass with native Windows video; gameplay uses dummy video/audio and injected events. Manual hardware input, macOS, remote CI and a complete playthrough remain unverified. Development-alpha status is retained.

Enlarged-diamond results for 0.1.26 are in [`research/container-owner-diamond-validation.json`](../research/container-owner-diamond-validation.json). The carrier marker returns to a faceted gold-rimmed diamond, enlarged from the original 13 × 13 to 25 × 21 at local (119,66), with J/P/K inside. Original icon pixels, carrier colors and tooltip behavior are retained. The diamond ends above the inventory view. All 48 owner captures verify every white glyph pixel (10 for J, 15 for P, 14 for K), distinct initials and consistency across modes, layouts and decorations. Each owner fixture passes 176 immediate/full redraw comparisons, 552 tooltip checks, 256 edge checks and the existing transfer, neutral-carrier, Escape and save/load cases.

Linux and Windows Release builds and CTest suites pass (5/5 each). Linux classic and widescreen integrations each pass in two processes; the packaged native Windows executable passes two widescreen processes and one classic process. All 177 corresponding widescreen captures per process match across platforms. Classic and widescreen ASan/LSan scenarios each pass in two Linux processes. The rebuilt and rerun reference matches two default 4:3 screenshots, four checkpoints and all 30 original chunks in each of two saves on both platforms. All 54 original files and eight bundled inputs remain unchanged. Separate runtime checks pass with native Windows video; gameplay uses dummy backends and injected events. Manual hardware input, macOS, remote CI and a complete playthrough remain unverified. Development-alpha status is retained.

Mental-owner results for 0.1.27 are in [`research/mental-owner-validation.json`](../research/mental-owner-validation.json). Ideas/Spells/Skills windows reuse the 25 × 21 J/P/K diamond at local (76,42), over the lower-right corner of the head illustration above the grid. The actor comes from the window's node, independently of selection or category; the passive tooltip reads, for example, "Julian's abilities". Window size, grid and original selection-driven hiding/reopening remain unchanged. The full diamond and text now use one clean indexed stamp and a matte blit, so normal opening presents the colors as well as the glyph. This also corrects immediate physical-marker presentation.

Each mental-owner fixture covers all brothers and categories, both panels, both sidebar layouts and both display modes. It passes 288 immediate/full diamond-region comparisons, 744 tooltip checks, 576 inside/outside edge checks, 72 passive clicks, 24 save/load cases and 24 Escape closures. Original header category clicks reuse the current window. Selection-driven hiding clears hover text; explicit fixture reopening checks an unselected actor's own identity. Window movement, hide/reopen and complete glyph pixels are covered. Seventy-two new captures compare the opaque diamond across categories, modes and layouts. Both fixtures finish before restoring their shared original checkpoint, with actor, position and RNG checked.

Linux and Windows Release builds and CTest suites pass (5/5 each). Linux CTest uses an isolated TMPDIR after a runtime discovery assertion failed in shared /tmp. Linux classic and widescreen integrations each pass in two processes; packaged native Windows passes two widescreen processes and one classic process. All 249 corresponding widescreen captures per process match across platforms. Classic and widescreen ASan/LSan scenarios each pass in two Linux processes. The rebuilt and rerun reference matches two default screenshots, four checkpoints and all 30 original chunks in each of two saves on both platforms. All 54 original files and eight bundled inputs remain unchanged. Gameplay uses dummy backends and injected events; separate native Windows video runtime checks pass. Fixture window movement uses setExtent, not manual dragging. Manual hardware input, macOS, remote CI and a complete playthrough remain unverified. Development-alpha status is retained.

## Reproduction

The optional **Widescreen (16:9)** setting keeps 640 × 480 as the default compatible mode. Its Linux and native Windows validation is recorded separately in [`research/widescreen-validation.json`](../research/widescreen-validation.json). The two-process scenario switches modes 17 times per process, checks both Options variants and sidebar types, compares sidebar pixels and the overlapping map view, preserves actor state and RNG during transitions, and exercises Save/Load, New Game, a copied original save, centered map/book dialogs, inventory clamping and movement in the newly visible map area. The second process starts at 854 × 480 from the saved preference. Public runtime tests cover framebuffer replacement without window recreation, stale background rejection, mouse/wheel mapping, letterboxing and Alt+Enter in both layouts.

Release build, all five public tests, both integrations and their ASan/LSan runs passed. Classic reference comparison again matched two complete screens, four simulation checkpoints and all 30 original chunks in each compared save. All 54 original files remained unchanged. Release and sanitizer results use SDL dummy video/audio backends. The separate WSLg X11 runtime attempt stopped at the fullscreen-startup assertion before reaching the new resize checks; it does not establish desktop fullscreen or hardware-input correctness. The packaged Windows 0.1.13 executable also passed the public runtime checks, two widescreen processes, the original-data classic scenario and reference comparison with dummy SDL backends. All ten wide captures match Linux byte for byte. Manual Windows desktop/input checks, macOS widescreen execution and a complete playthrough remain pending. Earlier platform results above describe their original versions and do not validate this new mode.

```sh
ctest --test-dir build -C Release --output-on-failure
python3 tools/fta2_data.py verify
python3 tools/integration_test.py --binary build/fta2-ce --output .cache/integration
python3 tools/integration_widescreen.py --binary build/fta2-ce --output .cache/integration-widescreen
python3 tools/reference.py build
python3 tools/reference.py run
python3 tools/compare_reference.py --reference-output .cache/reference/output --reference-saves .cache/reference/saves --engine-output .cache/integration/output --engine-saves .cache/integration/saves --allow-about-icon
```

The integration output directory must be fresh. To run another limited stability scenario:

```sh
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./build/fta2-ce --data-dir original-game --save-dir .cache/soak-saves --smoke-test .cache/soak-output --smoke-frames 10000
```

For memory checks with GCC/Clang, build Debug with `-DCMAKE_CXX_FLAGS="-fsanitize=address -fno-omit-frame-pointer"` and run the scenario with `ASAN_OPTIONS=detect_leaks=1:halt_on_error=1`. LeakSanitizer requires an environment that permits inspection of process threads.

## Required before declaring the port fully playable

- Document a complete playthrough. Verify doors, conversations, item manipulation, combat, spells, the map and area transitions separately; add reproducible regression scenarios.
- Manually verify the save/load dialog, all cursors and fonts in their respective screens, and input at different DPI settings.
- Listen to music and effects on actual devices and compare them with the reference. During a longer playthrough, check locations that trigger missing videos and speech.
- Run the configured CI, address any compiler differences and manually test Windows and macOS packages on both macOS architectures.
- Expand the regression suite using reproduced SAGA2 bugs. The limited stability run reports original `Sector::getSector` warnings about invalid coordinates; their impact outside this scenario has not been verified.

The local Linux package was built on Ubuntu 26.04 with GCC 15.2 and CMake 3.31.8. It bundles SDL; the target system supplies standard C/C++ libraries and graphics/audio services. Compatibility of this local package with older distributions has not been established. Linux CI builds on Ubuntu 22.04 to target an older system baseline.

The DE interface, new graphics and tools for story-script source files belong to a later stage. The original gameplay algorithms have been ported; complete functional parity requires the acceptance checks above.

## Physical container wheel, slot placeholders and game clock (0.1.28)

Results are recorded in [`research/inventory-clock-validation.json`](../research/inventory-clock-validation.json). Each integration process checks four combinations of aspect ratio and sidebar layout, four physical-frame decorations, 380 wheel assertions, 48 empty/occupied placeholder checks, 80 immediate/full inventory redraw comparisons, eight Options cases, twelve clock cases and four open-container/calendar save-load cases. Wheel checks cover fractional accumulation, both limits, grid edges, outside pixels, overlapping windows, modal blocking, a held item, pressed buttons, quantity selection, stationary object-hover cleanup and unchanged mental inventory input. Slot numbers use the original ThinFix8 font and palette color 67. Capacity and original scroll buttons are retained.

The **Show game time** checkbox remains 18 × 17 at (214,206) in both 263-pixel Options variants. Tests check its bottom-right click pixel and deferred application. The two-process widescreen run starts with the clock disabled, saves it enabled and verifies enabled startup on the second process. HUD tests cover paused time, actual midnight rollover, immediate normal/partial/full redraw parity, restoration after closing a covering window and loading the original calendar state. Original unobstructed-map parity is tested with the clock disabled after its startup preference is verified.

Linux and native Windows Release builds, CTest (5/5 each), two-process widescreen integrations and classic integrations passed. All 285 corresponding captures per widescreen process match byte for byte between Linux and Windows. Linux ASan/LSan passed both widescreen and both classic processes. Sanitizer work corrected fixture object pointers after the loader rebuilds its object pool, preserved the active test callback while nesting a modal hook and freed queued calendar status messages when clearing the status line. These fixes retain the original simulation and message-clear behavior.

Both classic comparisons match the existing pinned reference artifacts: two screenshots, four checkpoints and all 30 original chunks in each of two saves. The reference was not rebuilt or rerun for this change. All 54 original files and eight bundled Windows inputs remain unchanged. Packaged native Windows gameplay uses dummy SDL video/audio and injected events; its separate runtime suite also passes with native Windows video. The four physical decorations use one container prototype, with two additional original containers for overlap tests. Manual wheel/trackpad input, macOS and a complete playthrough remain unverified. Development-alpha status is retained.

## Empty-slot number contrast (0.1.29)

Results are recorded in [`research/inventory-contrast-validation.json`](../research/inventory-contrast-validation.json). Physical empty-slot numbers now use pale original-palette color 34 with a single-pixel dark outline in color 24. Their small ThinFix8 font, absolute numbering and centered placement are retained; centering includes the outline width. Quantity labels and occupied slots keep their existing rendering. A visual review of all four original frame decorations confirmed readable digits against the textured slot backgrounds.

Linux and Windows Release builds and CTest suites pass (5/5 each). Linux classic and widescreen integrations each pass in two processes. The packaged native Windows executable passes two widescreen processes, a classic integration and separate runtime tests with dummy and native Windows video. The existing inventory fixture again checks all four mode/layout combinations and frame decorations, with 48 placeholder checks and 80 immediate/full inventory redraw comparisons per process; its visibility assertion now requires both pale foreground and dark outline pixels. All 285 corresponding captures per widescreen process match Linux and Windows byte for byte.

Both classic comparisons match the existing pinned reference artifacts: two screenshots, four checkpoints and all 30 original chunks in each of two saves. The reference was not rebuilt or rerun. All 54 original files and eight bundled Windows inputs remain unchanged. Sanitizers were not rerun for this color/text-style change; the 0.1.28 sanitizer evidence above remains historical. Gameplay uses dummy SDL video/audio and injected input. Manual hardware input, macOS and a complete playthrough remain unverified. Development-alpha status is retained.

## Muted slot placeholders (0.1.30)

Results are recorded in [`research/inventory-placeholder-validation.json`](../research/inventory-placeholder-validation.json). Empty-slot digits now use muted warm-gray palette color 37 in place of the brighter color 34. The original small ThinFix8 font and thin dark outline in color 24 are retained. Visual review covers all four original decorations: numbers remain readable while giving less emphasis to empty slots.

Linux and Windows Release builds and CTest suites pass (5/5 each). Linux classic and widescreen integrations each pass in two processes; the packaged native Windows executable passes two widescreen processes, one classic integration and runtime tests with dummy and native Windows video. Each inventory fixture passes 48 placeholder checks and 80 immediate/full redraw comparisons across both display modes and layouts and all four decorations. All 285 corresponding captures per widescreen process match between platforms. Both classic reference comparisons match two screenshots, four checkpoints and all 30 original chunks in each of two saves, using the existing pinned reference artifacts without rebuilding or rerunning the reference. All 54 original files and eight bundled Windows inputs remain unchanged. Sanitizers were not rerun for this palette-index change. Gameplay uses dummy SDL backends and injected input; manual hardware input, macOS and a full playthrough remain unverified. Development-alpha status is retained.

## Night placement and Speech Volume (0.1.31)

Results are recorded in [`research/options-speech-validation.json`](../research/options-speech-validation.json). Night is now the last left-column checkbox, below Speech Text at (14,206), with the original 18 × 17 hit rectangle. Widescreen remains at (214,160); dialog height and explanatory text are unchanged. The integration fixture clicks both extreme Night corners and restores its original state. It adjusts Speech Volume to zero, an intermediate value and maximum in both Options variants, both aspect ratios and both sidebar layouts. A fresh configuration reader verifies the value saved automatically on leaving each dialog; fixture preferences are then restored.

The mixer now synchronizes speech gain under its audio mutex, including active streams. Distance attenuation stays in the channel volume, so new speech applies the setting only once. Speech adjustments no longer restart ambient loops or music. Public synthetic PCM checks compare actual stereo amplitudes at zero, 64, 128 and 255, clamp invalid values, repeatedly change an active stream, check speech mute and verify unchanged simultaneous music/effects. The supported DOS profile has no usable voice archive and remains unvoiced with its original text fallback; these checks do not demonstrate listening to original speech recordings.

Linux and Windows Release builds and CTest suites pass (5/5 each). Linux classic and widescreen integrations each pass in two processes. The packaged native Windows build passes two widescreen processes, one classic integration and dummy/native-video runtime checks. All 285 corresponding captures per widescreen process match across platforms. Both classic reference comparisons match two screenshots, four checkpoints and all 30 original chunks in each of two saves, using the existing pinned reference artifacts without rebuilding or rerunning the reference. All 54 original files and eight bundled inputs remain unchanged. Sanitizers were not rerun; resource ownership and lifetime rules are unchanged. Gameplay uses dummy backends and injected input. Recorded-voice listening, manual hardware input, macOS and a full playthrough remain unverified. Development-alpha status is retained.

## Optional original CD voices (0.1.32)

The user-requested full-CD archive was downloaded into `.cache/`, leaving `original-game/` untouched. Its `FTAVOICE.HRS` is 268,574,344 bytes, SHA-256 `34bd5c7e3b5982df3f84b274c05a0f056a2932dfd03f02d880be44e5a81353c3`, containing 4,320 original Shorten v1 mono 22,050 Hz recordings. All five shared HRES archives match the supported DOS installation; the CD's different Windows executable is neither used nor accepted as a DOS profile. Provenance and completed checks are recorded in [`research/voice-validation.json`](../research/voice-validation.json).

Linux Release builds and all six public CTest tests pass, including bounded Shorten regression checks for prediction history, block changes, stereo, unsigned PCM, truncated input and invalid dimensions/shifts. Every CD recording decodes successfully; all 4,320 PCM outputs match the pinned imported raw decoder exactly, including the final I194 resource beyond 256 MiB. The recordings contain 724,941,216 decoded PCM bytes, approximately 4 hours 34 minutes. This counts recordings, rather than voice actors or distinct dialogue lines; complete script-to-recording coverage has not been audited.

The Linux voice integration passes all four display-mode/sidebar combinations. It exercises queued and active playback, sequential segments, pause, abort, subtitle visibility, persistent dialogue choices, zero-volume/muted/missing/distant text fallback, migration from older forced mute and the final large-offset recording. The isolated fixture retains actor position, selected brother and RNG. An invalid explicitly selected archive is rejected. Classic and widescreen integrations each pass in two processes. The classic results match existing pinned reference artifacts: two screenshots, four checkpoints and all 30 original chunks in each of two saves. The reference was not rebuilt or rerun. All 54 original files and the optional voice archive remain unchanged.

Windows Release builds and all six CTest tests pass. The native Windows preflight package passes two widescreen processes, a classic process and all four voice display/layout combinations, including automatic discovery of `media/FTAVOICE.HRS` and migration from older forced mute. Its runtime checks also pass with the native Windows video backend; gameplay and voice scenarios use dummy SDL video/audio and injected events. Every Windows recording's PCM hash, length, rate and flags match Linux. The exact final Windows executable also passes all four voice combinations after a comment-only rebuild changed PE build-identification metadata; all program sections match the complete preflight. All 285 corresponding default widescreen captures per process match byte for byte, and the Windows classic comparison matches the same existing reference screenshots, checkpoints and 30 original chunks in each compared save.

Linux ASan/LSan passes all six public tests, all four voice integration combinations, both classic integration processes and decoding all 4,320 recordings, with PCM identical to Release. The synthetic UI runtime fixture now owns its pre-existing AudioInterface allocation with `unique_ptr`, correcting the leak exposed by the full public sanitizer run. Source and engine ZIPs contain no original media; the complete ZIP retains exactly eight verified data inputs, with voices supplied only in a separate local add-on.

Reproduce the original-media tests with a verified local CD archive and fresh output:

```sh
./build/fta2-voice-test /path/to/FTAVOICE.HRS .cache/voice-decoded.tsv
python3 tools/integration_voices.py --binary build/fta2-ce --voice-file /path/to/FTAVOICE.HRS --output .cache/integration-voices
```

A full voiced playthrough, subjective listening comparison, exhaustive script recording coverage and macOS validation remain pending. The product retains development-alpha status.


## Options alignment and single release ZIP (0.1.33)

Results are recorded in [`research/release-bundle-validation.json`](../research/release-bundle-validation.json). The right checkbox column now starts beside Auto-Aggression: Widescreen at (214,137), New layout at (214,160), and Show game time at (214,183). All retain their original 18 × 17 bounds and label spacing. Night remains below Speech Text at (14,206); Options retains its height and vertical position. The obsolete bottom fallback notice is removed. Both Options variants, both display modes and both sidebar layouts pass integration, including checkbox edge clicks, immediate redraws and speech-volume preference checks. Text fallback behavior is unchanged.

Linux and Windows Release builds and both public CTest suites pass (6/6 each). Packaging tests contain 18 synthetic cases covering embedded sources and verified voices, repeatability, version mismatch, invalid media, unsafe paths, library symlink preservation, conflicting entries and existing-output preservation. Linux passes two classic and two widescreen processes. The complete Windows preflight ZIP passes two widescreen processes, one classic process, all four voice/display/sidebar combinations with automatic bundled-media discovery, and runtime checks with dummy and native Windows video. All 285 captures per widescreen process match Linux byte for byte. The Linux runtime/source bundle also extracts and reports the expected version.

Classic Linux and Windows results match the existing pinned reference: two screenshots, four simulation checkpoints and all 30 original chunks in each of two saves. The reference was not rebuilt or rerun. All 54 original files and the four prior ZIPs present when this update started remain unchanged. Gameplay tests use dummy audio/video and injected events; native Windows video is exercised separately by runtime tests. ASan/LSan was not rerun for this Options geometry and packaging change. Manual hardware interaction, subjective voice comparison, macOS, remote CI and a complete playthrough remain unverified.

The local Windows delivery is now one ZIP containing the engine, SDL, licences, exactly eight verified DOS inputs under `data/`, the verified English voice archive under `media/`, and matching data-free engine sources as a ZIP under `source/`. The manifest records input and source hashes. CPack engine/source intermediates stay in `.cache/`; previous releases are preserved. Public CI is configured to publish one runtime ZIP with embedded sources per platform, without proprietary data. The final package retains the validated executable and is audited separately in local evidence. Development-alpha status is retained.


## Persistent diagnostics and villager death (0.1.34)

Completed results are recorded in [`research/diagnostics-validation.json`](../research/diagnostics-validation.json). Hot Keys no longer repeats the numeric-keypad note; keypad controls and the remaining dialogue caveat are preserved. The resulting capture was visually inspected. Persistent logs now record startup, SDL output, warnings, key/button input, save/load, voice requests and periodic world context. Fatal records include the last phase and selected brother's location. Windows also attempts a same-name minidump with captured exception information. Clean exits create no dump. Logs remain in the selected user/save directory, with no automatic upload. See the [architecture](architecture.md#persistent-diagnostics) for retention, limits and crash-handler ownership.

An isolated original-data test reproduced a double-free when Tadeus Caladrin (32788), carrying chest 103, completed his death animation. ASan identified duplicate deletion from the native retired-motion queue: `Actor::die()` removed the task during the original death callback, then the animation dispatcher removed it again. Removal now ignores already-retired tasks before any owner changes, RNG use, thread wakeups or duplicate enqueue. A synthetic regression covers repeated retirement without needing original data. Fresh-world integrations exercise Tadeus and Kwarrel (32797, also carrying a chest), both display modes and both sidebar layouts: eight processes each on Linux, native Windows and ASan/LSan. These fixtures move the brothers to the villager, allow activation, set vitality to zero and run the original animation and death script. Each confirms the death callback, normal exit, flushed world/save records and unchanged RNG after a repeated removal. They do not reproduce the user's exact save or combat sequence. All eight Linux/Windows death captures match.

Linux and Windows Release builds pass. Both public CTest suites pass 7/7, as does ASan/LSan. Synthetic diagnostics cover Unicode/spaced paths, flushed messages, retention, unwritable output, bounded routine logging, fatal records after the cap, and isolated fatal processes. Native Windows tests verify MDMP signatures for fault, abort and uncaught-exception cases; ASan keeps its own POSIX signal handlers. The synthetic cap fixture uses 64 KiB, while production defaults to 8 MiB. An initial Windows test run executed a stale image from the WSL share; rerunning from fresh native temporary copies passed. One Linux runtime rerun collided with an old temporary fixture; the final suite passes in an isolated temporary directory.

Linux also passes two classic and two widescreen integration processes. The complete Windows preflight package passes two widescreen processes, one classic process, four voice/display/sidebar combinations with automatic media discovery, eight villager-death processes, and runtime checks with native Windows video. All 285 captures per widescreen process match Linux. Classic Linux and Windows results match the existing pinned reference: two screenshots, four simulation checkpoints and all 30 original chunks in each of two saves. The reference was not rebuilt or rerun. All 54 original input files and all five earlier ZIPs present at the start remain unchanged.

The delivery remains a single complete Windows ZIP with the engine, SDL, licences, eight verified DOS inputs, verified English voices and matching data-free engine sources. CPack intermediates stay in `.cache/`. Package auditing checks contents, source bytes, the validated executable and checksums. Gameplay tests use dummy backends and injected events; native Windows video is tested separately. A full playthrough, the user's exact save, manual hardware interaction, subjective audio comparison, macOS and remote CI remain unverified. Severe process corruption, forced termination or storage failure may prevent crash capture. Development-alpha status is retained.

Reproduce the isolated death regression with a fresh output directory:

```sh
python3 tools/integration_diagnostics.py --binary build/fta2-ce --voice-file /path/to/verified/FTAVOICE.HRS --output .cache/diagnostics-new
```

Omit `--voice-file` for the supported DOS-only profile. Neither the fixture nor logging writes into the original installation.


## Mental inventory scrolling (0.1.35)

Completed checks are recorded in [`research/mental-scroll-validation.json`](../research/mental-scroll-validation.json). Ideas/Spells/Skills windows now share the physical-container wheel routing and muted empty-slot placeholders. The original 20 rows of four slots remain, with four rows visible and absolute numbers 1–80. Switching category through the head, sidebar action or keyboard returns to row zero and clears fractional input; selecting the same category retains it. The common category setter refreshes a stationary grid hover. Death inventories and fixed sidebar slots remain unchanged. No settings, simulation rules or save metadata are added.

Each integration process checks 72 brother/category/panel/layout combinations, 1,680 wheel assertions, 216 placeholder checks, 504 immediate/full grid redraw comparisons, 216 category-path assertions, 72 ability selection cases and 24 moved-window save/load cases. Input cases cover fractions, discarded steps at limits, grid edges, leaving the grid, overlap priority, quantity selection, a pressed button, scrolling while holding an ability and stationary tooltip cleanup. Both Options variants also block mental grids beneath them. Existing scroll-button behavior and capacity are retained. True skills preserve their original refusal to be picked up. Original abilities are temporarily moved to the last row; empty categories borrow an existing intangible. Parents and positions are restored before saving, then the initial checkpoint and RNG seed are restored after the loader's region activation. Empty and occupied captures were visually inspected.

Linux and Windows Release builds and both public CTest suites pass 7/7. Linux passes two classic and two widescreen processes. Native Windows passes two complete-package widescreen processes, one classic process, four bundled-voice cases and separate runtime checks with dummy and native Windows video. All 357 corresponding widescreen captures per process match Linux byte for byte. Linux ASan/LSan passes all seven public tests, both widescreen and both classic processes. The expanded classic sanitizer fixture initially exceeded the old 120-second process budget; the integration budget is now 300 seconds and the fresh rerun passes. The original chest-carrying villager death regression passes eight isolated processes each on Linux, Windows and ASan/LSan; all eight Linux/Windows death captures match.

The pinned reference was rebuilt and run into fresh output. Both Linux classic processes and the Windows classic process match its two screenshots, four checkpoints and all 30 original chunks in each of two saves. All 54 original files remain unchanged. The single complete Windows ZIP contains the engine, SDL, licences, eight verified DOS inputs, verified English voices and matching data-free sources. Earlier archives are preserved. Gameplay uses dummy SDL backends and injected input; manual wheel/trackpad use, macOS, remote CI and a full playthrough remain unverified. Development-alpha status is retained.


## Spell drag ordering (0.1.36)

Completed checks are recorded in [`research/spell-order-validation.json`](../research/spell-order-validation.json). Spells can be dragged within their own mental grid, with occupied slots swapped and wheel input available during a drag. A four-logical-pixel movement on either axis distinguishes dragging from the original click selection. Dropping outside the grid cancels; original map clicking and double-click use remain available. Existing object coordinates preserve per-brother order in saves without new metadata. Ideas and Skills retain their previous interaction.

Each integration process exercises all 24 display/layout/panel/brother combinations: 96 moves, 24 swaps, 288 cancellation/no-op assertions, 168 wheel inputs, 264 immediate/full redraw comparisons, 72 ordinary-click/map-click/double-click cases and 24 order-persistence cases. Cases include sub-threshold movement, exact grid edges, fractions, first/last rows, a covered foreign window, category changes, focus loss, display changes, brother changes, save/load during a gesture and Escape while dragging. Pure rearrangement retains the original object identities, parents, mana and RNG. Two existing spells are temporarily relocated and other category contents hidden; checkpoint restoration removes every test change and queued original use action before baseline comparisons. Physical containers, all three mental categories, document wheel handling, modal blocking and stationary tooltips also pass the existing integration suite.

Linux and Windows Release builds and public CTest suites pass 7/7; Windows tests execute as native host processes. The sandbox initially blocked WSL/Windows interop before binaries could run; the permitted host rerun passes. Linux passes two classic and two widescreen integration processes. Native Windows passes two complete-package widescreen processes, one classic process, four bundled-voice cases, eight villager-death regressions and separate runtime checks with native Windows video. All corresponding widescreen captures match Linux byte for byte. Linux ASan/LSan passes all seven public tests, two widescreen and two classic processes and eight death regressions.

The pinned reference was rebuilt and run into fresh output. Linux, Windows and sanitizer classic scenarios match both screenshots, four checkpoints and all 30 original chunks in each of two saves. All 54 original files remain unchanged. Release 0.1.36 uses one complete Windows ZIP with matching data-free sources, eight verified DOS inputs, verified English voices and checksums; previous archives are retained. Gameplay uses dummy SDL backends and injected input. Manual hardware drag/wheel use, macOS, remote CI and a full playthrough remain unverified; development-alpha status is retained.


## Windows CI Unicode paths

The application and diagnostics-test entry points on Windows now pass a null argument vector to `SDL_RunApp`, requesting UTF-8 arguments from the native Unicode command line instead of forwarding the CRT's code-page-dependent strings. `Native::Path` uses explicit constructors so inherited narrow-string overloads cannot bypass UTF-8 conversion. The public runtime test checks constant and mutable pointers, string temporaries, native strings and assignment against a Unicode filesystem path. The diagnostics fixture reads UTF-8 logs explicitly and also starts the real application with synthetic data/save directories containing spaces and Czech characters; resource validation fails as expected while the diagnostic log must appear in the requested directory. No original data is needed.

Linux and Windows Release builds pass; both public CTest suites pass 7/7, including Unicode logging, crash dumps and the application startup regression. The Windows build uses Zig and runs as native Windows host processes; MSVC is not installed locally, so the GitHub Actions MSVC rerun remains pending. The Linux original-data integration passes both initial and restart processes. Both match the existing pinned-reference output: two screenshots, four checkpoints and all 30 original chunks in each of two saves. Original-data verification and the integration's before/after hashes confirm all 54 input files are unchanged. Development-alpha status is retained.


## Physical container ordering (0.1.37)

Completed checks are recorded in [`research/container-order-validation.json`](../research/container-order-validation.json). Physical containers exchange incompatible occupied slots with the original two-click controls. Compatible merging/stacking and nested insertion retain priority, including rejected nested insertion. Cross-container drops and use actions retain their original dispatch. A whole destination stack moves with its hidden members; partial merged sources or a source slot containing other items do not exchange. Slot coordinates preserve order in existing saves.

Each integration process covers twelve display/layout/brother combinations, all four original physical decorations, carried and ground containers, 60 swaps, 72 original-action priority checks, 60 guard assertions, 60 immediate/full redraw comparisons and twelve save/load cases. Input checks include both grid corners, moved/covered windows, modal blocking, Escape and scrolling with a held item to the last row. The original merge, stack and insertion implementations are invoked after verifying their UI dispatch and cancelling the queued fixture action; pure swaps queue no motion and preserve identities, parents, quantity, weight, volume and RNG. Seven temporary objects and any original merge remainders are discarded by checkpoint restoration. Ground containers avoid the deliberately heavy fixture carrier's capacity limit during native insertion checks. The temporary appearance change is restored; original data is never edited.

Linux and Windows Release builds and public CTest suites pass 7/7; Windows is built with Zig and executes natively. Linux and native Windows each pass two widescreen processes; Linux passes two classic processes and Windows one. All corresponding widescreen images match byte for byte. The Windows preflight complete ZIP also passes four bundled-voice cases, eight original villager-death regressions, source/data verification and the native-video runtime check. Linux ASan/LSan passes seven public tests, two classic processes and two widescreen processes.

The pinned reference was rebuilt and rerun into fresh output. Both Linux classic processes, Windows classic and both sanitizer classic processes match two reference images, four checkpoints and all 30 original chunks in each of two saves. All 54 original files remain unchanged. The single complete Windows ZIP includes eight verified DOS inputs, verified English voices, matching data-free sources and checksums; older archives remain intact. Manual hardware input, native MSVC/macOS builds and a full playthrough remain unverified for this release. Development-alpha status is retained.


## Automatic carried storage (0.1.38)

Completed results are recorded in [`research/carried-storage-validation.json`](../research/carried-storage-validation.json). Physical gifts to a living brother keep the original receive-script and main-inventory priority. When none of the nine ready slots can accept the item, unlocked carried containers are tried breadth first, in row/column order. Closed containers are eligible; locked branches and the incoming container's subtree are excluded. Trials preserve original merge/stack, explicit-slot insertion and capacity checks, stop after a script changes the source, and avoid generic parent/ground insertion fallbacks. Exhaustion uses the original ground drop. Automatic merging avoids quantity truncation by using an empty slot for an overflowing pile. No configuration, public API or save-format fields are added.

Each process covers twelve display/layout/brother combinations: 168 placement checks, 96 guards, 48 real-interpreter script checks, 36 original UI deliveries, 24 redraw comparisons and twelve save/load cases. Fixtures include main-inventory precedence, brother-to-brother transfer, direct-container order differing from creation order, two deeper levels, closed and locked branches, full-tree exhaustion, partial merging, main-slot merging, stacking, overflow quantities, native bulk/mass rejection and cycle exclusion. Both portrait panels and the map queue the original task and finish through actual motion updates. Destination-icon pixels are captured before the normal world frame or forced redraw; whole visible grids are compared after the normal frame, which updates transparent gaps beneath moving actors.

Two lightweight copies of original prototypes isolate capacity tests. Short script-return and source-mutation programs temporarily replace only cached in-memory code and method entries, restored by scope; original files are never patched. Save checkpoints restore temporary objects, actor state, prototypes, pending actions and RNG before the ordinary parity scenario continues.

Linux and Windows Release builds pass, with 7/7 CTest checks for each and 7/7 under ASan/LSan. Windows uses the Zig cross compiler; C++ tests execute natively and portable Python tests run on the Linux host. Linux passes two classic and two widescreen processes; the Windows complete preflight passes one classic and two widescreen processes, four bundled-voice cases, eight original villager-death regressions and dummy/native-video runtime checks. All corresponding widescreen captures match byte for byte; all 393 previous 0.1.37 captures in each Linux process remain unchanged. ASan/LSan passes two classic and two widescreen processes. Existing container/spell ordering, wheel, tooltip and UI regressions remain enabled.

The pinned reference was rebuilt and rerun into fresh output. Both Linux classic processes, Windows classic and both sanitizer classic processes match the two reference images, four checkpoints and all 30 original chunks in each of two saves. All 54 original files remain unchanged. One complete Windows ZIP includes eight verified DOS inputs, verified English voices, matching data-free sources and checksums; older packages are preserved. Manual hardware input, native MSVC/macOS builds and a full playthrough remain unverified. Development-alpha status is retained.


## DOS color-bank recovery (0.1.39)

Completed checks are recorded in [`research/dos-color-map-validation.json`](../research/dos-color-map-validation.json). The user reported brown Bellows and Book icons in DOSBox while native rendering was cream-colored. The DOS color builder at file offset `0xB89A4` scales the bank by eight at `0xB89DB` and adds data-object address `0x1AA78` at `0xB89E2`. With data-object file base `0x1A90A4`, this locates the table at `0x1C3B1C`. The previous `0x1C3B24` recovery omitted the empty first bank and included eight bytes from the following structure, shifting all selected sprite schemes. The corrected 198-bank, 1,584-byte table restores the brown icons. Both native and independent Python extraction use the corrected offset and updated resource-pack checksum. Startup regenerates the user resource pack; original data, settings, simulation and save formats are unchanged.

A new public synthetic extraction case checks the zero first bank, final valid bank and exclusion of a trailing sentinel. It also fails when the former eight-byte shift is deliberately reproduced. An isolated helper linked to the existing Release renderer loads the original prototypes and sprite set, then compares color tables and every indexed pixel for Bellows and all nine Book variants against independent decoding using the address read from DOS machine code. All ten icons match. An original-data scan checks the selected banks in all 970 object prototypes and 68,992 bank selections across actor schemes are inside the corrected table. Before/after icon previews are kept only in the local cache. No automated DOSBox screenshot comparison was performed.

Linux and Zig Windows Release builds pass; both public CTest suites pass 7/7, including seven Python data cases. Linux passes two classic and two widescreen processes. The Windows complete preflight passes one classic and two widescreen processes, four bundled-voice cases, eight original villager-death regressions and runtime checks with dummy and native Windows video. All 405 corresponding widescreen captures in each process match Linux byte for byte. ASan/LSan passes 7/7 public tests and both classic processes; separate sanitizer widescreen processes were not rerun for this resource-offset change. Existing inventory, spell ordering, carried-storage, wheel, tooltip and layout regressions remain enabled.

The pinned reference was rebuilt and rerun with a freshly extracted corrected pack. Both Linux classic processes, Windows classic and both sanitizer classic processes match its two images, four checkpoints and all 30 original chunks in each of two saves. Those chunks also remain identical to 0.1.38. Earlier image references shared the bad extraction offset and cannot establish original DOS color accuracy; corrected screenshots are intentionally different. All 54 original files remain unchanged.

The single complete Windows 0.1.39 ZIP includes matching data-free sources, eight verified DOS inputs, verified English voices and a checksum. Previous archives are retained. Native MSVC/macOS builds, manual hardware input and a full playthrough remain unverified. Development-alpha status is retained.


## Options and Hot Keys alignment (0.1.40)

Completed checks are recorded in [`research/dialog-layout-validation.json`](../research/dialog-layout-validation.json). Options and Hot Keys now use the same 47-pixel title text area as Load Game, moving the titles down four pixels and centering on the visible plaque without its right shadow. Options retains its size, position and controls. Hot Keys grows from 487 × 320 to 487 × 336, with 14-pixel shortcut rows, consistent spacing around the explanatory note and a centered Close button at (179,292). Its 14-pixel bottom inset keeps the button inside the frame. Original artwork, fonts, shortcuts and modal actions are retained.

Linux and Zig Windows Release builds and both public CTest suites pass 7/7. Linux passes two classic and two widescreen processes; the complete Windows preflight passes one classic and two widescreen processes, synthetic voice checks and runtime checks with dummy and native Windows video. Each widescreen process opens Hot Keys in all eight aspect/layout/Options-variant combinations, checks the bottom-right Close click or Escape, and verifies restored Options modal focus. Their opaque plaques match pixel for pixel across all eight combinations. Both platforms produce identical 413 widescreen captures in each process, plus the seven compared classic menu captures. Compared with 0.1.39, only the 819 title pixels change in either Options variant; its body and the Load Game dialog remain unchanged.

The pinned reference was rebuilt and rerun. Both Linux classic processes and Windows classic match its two game images, four checkpoints and all 30 original chunks in each of two saves. All 54 original files remain unchanged. One complete Windows ZIP includes eight verified DOS inputs, verified English voices and matching embedded data-free sources. The previous 0.1.39 archive remains unchanged. Gameplay checks use injected input and dummy video/audio. ASan/LSan was not rerun for this geometry-only correction. Native MSVC/macOS builds, manual hardware input and a full playthrough remain unverified. Development-alpha status is retained.


## CI compiler and diagnostics portability (2026-10-11)

Completed local checks and the supplied CI failures are recorded in [`research/ci-platform-validation.json`](../research/ci-platform-validation.json). AppleClang 15 on macOS 14 rejected `Point(x, y)` aggregate initialization in the physical-ordering probe. Brace initialization with explicit `int16` conversions removes that compiler dependency without changing the point type or coordinates.

The Windows MSVC build completed, but its diagnostics test failed because the uncaught C++ exception text was missing. Installing the native exception filter superseded the MSVC runtime filter that converts unhandled C++ exceptions to `std::terminate`, as described by [Microsoft](https://devblogs.microsoft.com/oldnewthing/20250710-00/?p=111366/). The handler now records the original exception and dump before passing MSVC exception code `0xe06d7363` to the previous filter. Capturing first also preserves the dump if termination inside the filter aborts without reentering the top-level handler.

Two synthetic Windows cases cover a previous filter that returns `EXCEPTION_CONTINUE_SEARCH` and one that terminates with an active C++ exception. The first reproduced the missing delegation before the correction. The second exposed missing dumps when delegation preceded capture; both pass with the final ordering. The original uncaught-exception-text assertion remains, and all five Windows fatal cases require an `MDMP` file plus phase and world context.

Linux and Zig Windows Release builds pass. Both public CTest suites pass 7/7, and Linux ASan/LSan passes 7/7. Windows C++ processes run on the native Windows host; Python orchestration runs on Linux. Native AppleClang/macOS, native MSVC and remote CI have not been rerun here and still require confirmation in the next CI run. Original-data gameplay integration and distribution packaging were not rerun for this compiler/test-fixture and Windows diagnostics correction. Development-alpha status is retained.

The subsequent supplied macOS build log (2026-10-10 22:06 UTC) reached another parenthesized aggregate initialization, `StaticPoint32(px, py)`, in the carried-storage probe. It now uses `StaticPoint32{px, py}`. A local Clang 21 syntax/AST check of the complete probe's `Native` declarations finds one `CXXParenListInitExpr` with the old expression and none after correction; this checks other aggregate types as well as `Point`. Linux and Zig Windows Release builds and both CTest suites (7/7 each) were rerun successfully. This follow-up does not change gameplay or data access; original-data integration, sanitizer runs and packaging were not repeated. Native macOS confirmation remains pending.

## Windows crash dump worker exclusion (2026-10-11)

The supplied Windows [release run](https://github.com/Celtian/fta2/actions/runs/38162860463) built successfully but passed only 11/12 tests: the first synthetic fault could not write a minidump (`0x800706F8`, `ERROR_INVALID_USER_BUFFER`). The [desktop run of the same commit](https://github.com/Celtian/fta2/actions/runs/38162826961) passed on all three platforms, including Windows diagnostics. The existing diagnostic suite also passed locally on native Windows before modification, so the specific cause of the hosted failure remains unconfirmed.

The dedicated dump writer now excludes its own thread with `IncludeThreadCallback`, following [Microsoft's guidance for in-process dump workers](https://learn.microsoft.com/en-us/windows/win32/api/minidumpapiset/nf-minidumpapiset-minidumpwritedump). The faulting thread and captured exception context remain included. The synthetic tests retain all five fatal cases and now parse the dump's thread and exception streams to require the faulting thread, a nonempty saved register context, and exclusion of the writer thread. The writer's ID is recorded in the crash log for that check. Tests are not skipped or retried to hide dump failures.

Linux and Zig Windows Release builds and both public CTest suites pass 12/12. Windows processes execute on the native Windows host, with Python orchestration on Linux. The five Windows fatal cases pass the thread and register-context checks. Local build/test logs are retained in `.cache/release-dump-{linux,windows}-{build,ctest}.log`. Hosted MSVC validation of the changed writer is still pending; this mitigation is not yet evidence that the intermittent CI failure is resolved. No gameplay or original-data access changed, and original-data integration and sanitizer checks were not repeated.

## Complete GitHub release packages (2026-10-11)

The user explicitly requests ready-to-play GitHub downloads with game data and English voices on every desktop platform. Evidence is recorded in [`research/complete-release-validation.json`](../research/complete-release-validation.json). Desktop build/test jobs remain data-free. The publication job obtains a separately pinned repository release input, verifies the archive and every individual file, and assembles complete packages. Missing or damaged input blocks publication instead of producing engine-only downloads. Sources retain their data exclusions.

All 28 synthetic package/input cases and 32 release cases pass, along with Linux CTest 12/12 and actionlint. Actual complete Windows, Linux and macOS ZIPs were assembled from the published v0.0.4 engine assets, retaining their engine/source bytes, Unix executable modes and safe SDL library links. Every package passes the exact eight-file data allowlist, verified voice hash, source/provenance and checksum audit. The Windows and Linux root launchers both complete the voice scenario with a fresh profile, unrelated working directory, and no data or voice path arguments. All 54 original installation files remain unchanged. Native macOS startup, the revised hosted workflow and a full playthrough were not run. The original release ZIPs, checksums and notes are preserved locally; remote setup/publication awaits approval after automatic review rejected the maintainer-draft upload. Development-alpha status is retained.

The subsequent hosted [v0.0.5 release run](https://github.com/Celtian/fta2/actions/runs/38166873442) passed all three desktop build, test and package jobs. Publication failed while downloading the missing `release-inputs-v1` draft, before complete package assembly. A repository query confirmed the draft is absent and the repository is currently public. Automatic review again rejected the prepared input upload pending explicit approval; no data was uploaded. Download errors now identify the required repository, draft and asset and point to the documented one-time setup and failed-job recovery. All 28 package/input tests and 32 release tests pass after this diagnostic change. Complete hosted packages and native macOS startup remain unverified.

After the user explicitly approved the input upload to the unpublished draft in the public repository, the prepared archive was uploaded. GitHub's asset size and SHA-256 match the pin, and the input remains a draft. Rerunning only the failed publication job succeeded and published [v0.0.5](https://github.com/Celtian/fta2/releases/tag/v0.0.5). All three downloaded player ZIPs pass the complete-package audit and match the published checksums. Native Windows and Linux root-launcher voice scenarios pass with fresh profiles, unrelated working directories, bundled data/media and no data or voice path arguments, using SDL dummy video/audio. All 54 original files remain unchanged; older releases were not modified. Native macOS startup and a full playthrough remain unverified. Results are recorded in [`research/release-0.0.5-validation.json`](../research/release-0.0.5-validation.json).
