# Hunter's Workshop: the plan for 0.4.6 (archived)

The part of [plan.md](../plan.md) that led to 0.4.6, released 2026-11-28 (`f380068`, engine id
`hunters-workshop-146`): its betas, the track to the release, the release candidate's phase and
the waiting list as they stood at the release, then what was closed between 0.4.4 and 0.4.6.
Moved here on 2026-12-04. The open items stayed in plan.md's register; of the waiting list, Run C
(only before beta 15) and beta 15's second-load run (covered by later runs) were closed, and the
rest moved to the register's "Checks not made".

## 0.4.6, the memory model release (released 2026-11-28)

The detail of every beta (its parts, switches, test runs and what it must show) is in
[memory-model.md](../memory-model.md). The numbers after beta 8 may shift with what each log shows;
the order of the work does not change without the tester. Renumbered 2026-11-08 after the design
check: beta 10 measures the owner rule, beta 11 acts, and depth, buffers and shaders moved on one;
then the game's buffers went before depth (the tester, with beta 11): buffers 12, depth 13. On
2026-11-15 The Hunter's Dream's online update took beta 14 (the tester's call): the memory work's beta
14 is 15.

| Beta | What it does | State |
|---|---|---|
| 1 to 7 | The caches follow the game's create, destroy and release calls: textures built in the game's create call, nothing freed on a release, YEBIS's and Scaleform's textures followed, YEBIS's same-memory targets kept across its rebuilds | Done; beta 7's log read 2026-11-08 |
| 8 | GPU-owned surfaces start from their predecessor or empty, never from memory, and take no hashes; dead targets' images reused by new ones of their shape; write-watching replaced by the calls for game textures (off, counted); the logging for betas 9 to 13 | Built 2026-11-08 (engine id 92). Run A read: the rebuild stalls gone (frames in play 28.5 ms or less but one of 41.6). Run B read: no hitch, frames in play 33 ms or less; the tester's look at the picture decides part 4 |
| 9 | The game's targets unwatched by default; YEBIS's and Scaleform's write calls hooked; the GPU's earlier writes to a surface's memory measured (`BB_TAKE_EARLIER_WRITES=0` leaves them out); the writer of textures made with their data named; the design note for the owner rule | Built 2026-11-08 (engine id 93). The tester's run read: a clean session, frames in play 28.2 ms or less but two after loads; the writers named. The design check revised the order (beta 10 measures first) and the tester agreed |
| 10 | Beta 9's hole closed (a texture made with its data marks the images over it written); the census of live textures made over each other; the owner rule counted alongside today's rules without acting; textures made with their data unwatched | Built 2026-11-08 (engine id 94); waits on the tester's run |
| 11 | Images belong to their textures: an image of a game's texture retired with it (unless a draw used it since), the old guesses kept for the rest; any texture made without data takes the image of its shape it is made over (`BB_IMAGE_OWNERS=0` keeps the old rules) | Built 2026-11-08 (engine id 96). The tester's run read: clean, smooth, textures about 8-11% lower in VRAM and more handed back after loads; the driver's total set by the game's buffers |
| 12 | The game's buffers by the calls: the pages of the game's GX buffers holding no GPU data watched by their creations and releases, not by protection; every GX resource's memory handed back at its destroy; the engine's own CPU stores told; a sampling net for writes no call tells (`BB_WATCH_GAME_BUFFERS=1` watches as before) | Built 2026-11-09 (engine ids 97-98). The tester's run read: clean, write faults down 76%, the net found no untold write; read in full: each minute's report makes a 26-30 ms frame (since beta 5), and the extra compiles were the GPU cache recompiled for a file it need not hash |
| 13 | Beta 12's follow-ups: the labels' check, write faults counted by what watched their page, loading lines naming their area (the depth items, the minute report's move and the GPU cache's identity dropped by the tester, 2026-11-09) | Built 2026-11-09 (engine id 99). The tester's run read: clean; a label over a VRAM copy about every 25 s (fixed), the create calls' faults explained, the frames after loads broken down; the second m34 entry not in the route |
| 14 | The Hunter's Dream's 0.2.31 update: NpSignaling ported from bbhost v0.2.35 (the games' greeting), Matching2 on it, the P2P port (greetings, 64 KB, pieces over 1,200 bytes), the NpId compares, character names; bbhost's sign-in check and one poll in flight; players' addresses masked in the log; a line per session; tested against bbhost's own code (`online-update.md`) | Designed 2026-11-15. The tester (2026-11-16): parts 1-5 agreed, 6-9 to discuss, no 0.4.5 hotfix, no launcher sign-in display. Parts 1-5 built 2026-11-16 (engine id 100), their tests passing here (the handshake the same as bbhost's own code); parts 6-9 chosen by the tester and built 2026-11-21 (engine id 101): the game told it is signed out while the server refuses the sign-in, one poll out, addresses masked in the log, a line per session. Waits on the tester's runs with updated players |
| 15 | Work moved into the loading screen (the memory work's beta 14 until 2026-11-15): compile bursts on spare processor time (burst threads at idle priority, raised while a frame waits for theirs, at most one compile thread per physical core, on the efficiency cores where there are any, none under Wine by default; `BB_PIPELINE_BURST`, `BB_CPU_SETS`; the start-up build on all logical processors but one, at most 16), the game's buffers made during a loading screen uploaded during it (`BB_LOAD_UPLOAD`), surfaces' memory made during the loading screen by learned shape (`BB_READY_SURFACES`), the create calls telling the engine before their copy (`BB_COPY_NOTICE`), one line per load on its first frames. Pipelines for areas the PC has never drawn are not buildable from the game's calls: that needs keys from elsewhere (the catalog row) | Designed 2026-11-10 (`memory-model.md`). Discussed with the tester 2026-11-22: all five parts kept (part 3 for cards where making surfaces is slow (the 3070 Ti), though the tester is on the 9070 XT); part 1 redesigned around the game's threads and processor types, CPU sets for HW's burst threads agreed; 2026-11-23: no measuring of spare capacity (the scheduler does it), the system told what the burst threads are instead. Built 2026-11-23 (engine id 102): all five parts, each with its switch, all four off in safe mode |
| 16 | Textures follow their calls (the memory model's rule 3): YEBIS's textures made with their data unwatched (the faults are YEBIS's shared vertex buffer, packed beside its utility textures, written for every post-processing pass), Scaleform's planes unwatched (told by their unmap), a texture net for writes no call tells, what still faults named (`BB_WATCH_YEBIS_TEXTURES`, `BB_WATCH_SCALEFORM`, `BB_TEXTURE_NET`) | Designed 2026-11-24 (`memory-model.md`); the tester's go-ahead the same day. Built 2026-11-24 (engine id 103): all four parts, three with a switch (part 4 counts only); safe mode watches every image already (`BB_WATCH_GAME_TEXTURES=1`). The first run (`5dbb0102`): the YEBIS faults unchanged (its utility textures made without data stayed watched), the net finding nothing, beta 15's parts working; engine id 104 the same day: every YEBIS texture left to the calls, the net in two lanes, the hand-over fixed, the remaining watchers named |
| 17 | Shaders and pipelines (rule 5): shader translation off the GPU thread; the GPU cache kept across engine updates that change nothing it stores (built, then reverted in engine id 119); the catalog decided | Researched and designed 2026-11-25 (`memory-model.md`); the tester: parts 1 and 2 yes, the catalog later. Built the same day (engine id 114): the cache checked by its output on a new fingerprint and kept whole when it translates the same (`BB_GPU_CACHE_CHECK`), translations queued ahead by the draw-prep workers onto the compile threads and published by stage A (`BB_TRANSLATE_AHEAD`, off in safe mode). Its runs to read: a warm one (the first start keeps the cache) and a cold one |
| Release | Switches settled with the tester, old paths agreed on removed, a small-card run, the docs, a release-candidate run | Release candidate, engine id 146 (2026-11-28): switches settled, research out, log wording, docs; the tester's release-candidate runs done (`20261128_030439`, `_030936`); the small-card run and the NVIDIA checks left for now (the tester) |

### The track to the 0.4.6 release

Agreed order of work from 2026-11-24 (the tester: "I need a proper track for how we're going to be
working on finalizing this release"). Each phase ends at its gate, read from the tester's logs.

**How each beta goes:** research (code, logs, the 1.09 executable) → the design written into
`memory-model.md` with the register rows it takes → the tester's review and go-ahead → built with a
switch per part, native tests that fail on deliberate breaks, syntax checks on clang, g++ and MinGW
→ pushed with its engine id → the tester's named runs → the logs read, every finding a register row
→ the gate decided with the tester. Nothing in the launcher's pages or settings without asking first.

**Phase A: beta 15 closed (runs only, nothing to build; the tester runs them with beta 16's build,
2026-11-24: beta 15's switches stay).**

1. The usual route with a second load (a lantern, or the Dream and back): part 3 makes and hands out
   surfaces (`surfaces ready N, taken M` above 0 in the second load's line).
2. The same route with `BB_LOAD_UPLOAD=0 BB_COPY_NOTICE=0`: whether the 2 s first in-game frame
   comes back (which part removed it), and whether YEBIS's write faults drop (part 4's share).
3. Online with other players (beta 14 untested there): summoned, and joining another world (the
   "Checks not made" item).
4. AMD FSR with AMD's checks on (`BB_AMD_FSR_DEBUG=1`; the tester, 2026-11-24): any
   `Upscaler: AMD FSR warning` line is a finding. Then a short look with `BB_AMD_FSR_DEBUG_VIEW=1`
   (AMD's debug view in place of the picture; works from the build after `f275ad2`). **Done
   2026-11-25:** the checks on in `27b942f1` with no finding under FSR 4.1.2; the menu's "Show AMD
   FSR's own view" turned on and off in `c2979378`: FSR made again each way (81.0 MiB with the view
   allowed, 76.5 without; ready in 0.0-0.1 s), its cost unchanged (0.50 ms a frame); one frame of
   121 ms in the 5 s the view was turned on, none when it was turned off. The view itself (the tester's
   screenshots, FSR 4.1.2 at Native AA, standing still): motion vectors dark (zero, no jitter in
   them); the history blend grey on sharp still edges in both scenes, broad purple patches only on
   the walls and pedestals around candles and lamps (light that flickers every frame), and in a dark
   room only scattered specks that move from frame to frame (dust particles, which carry no motion
   vectors, and noise in dark lighting). As AMD describes it working.

Gate: no new problem; part 3 seen working; the A/B read.

**Phase B: beta 16, textures follow their calls (rule 3).**

- Why: textures are the last of the game's resources still watched by page protection. Its
  symptom in beta 15's runs: one writer (`+0xc21ef2`) faulting 8-12 times a second, into small
  tables (256x1, 16x16, 1x1) and the data beside them, each fault taking the texture cache's lock on
  the game's thread.
- Found 2026-11-24 in the 1.09 executable: the writes are YEBIS's quad vertices, written into its
  shared vertex buffer for every post-processing pass; that buffer is packed beside YEBIS's small
  utility textures (dither, spectrum, film grain, fade), whose images watch the shared pages. Those
  textures are made with their data and written only through YEBIS's own calls.
- Built 2026-11-24 (engine id 103; `memory-model.md`, beta 16): YEBIS's textures made with their
  data unwatched (`BB_WATCH_YEBIS_TEXTURES=1` watches them), Scaleform's planes unwatched
  (`BB_WATCH_SCALEFORM=1`), a texture net hashing the unwatched textures the CPU fills for any write
  no call tells (`BB_TEXTURE_NET=0` turns it off), and what still faults named in a minute line.
- Gate: image write faults "beside a live resource" and on Scaleform's planes near zero, the net
  finding nothing, no visual difference (YEBIS's dither, grain, spectrum and fade, the UI), frame
  times unchanged or better.

**Beta 16's last part, designed 2026-11-25 for the tester's review, built the same day (engine id `hunters-workshop-106`): the remaining faults' step 1, sharpening, the reactive mask's line.**

- *Where the remaining faults come from (read 2026-11-25).* 146-343 write faults a minute are left,
  almost all on images over memory no resource the engine follows holds, in YEBIS's heap: small
  RGBA8 textures (1x1 to 256x256), a 64x1/32x1/16x1 set and a 64x64-to-4x4 R8 chain, each its own
  allocation (a 0x100 gap between them). Writers beside them: YEBIS's quads on one page and the
  game heap's free from `0x2929780` (reached through a function pointer; first read as a `memcpy`). Ruled out by reading the
  1.09 executable: YEBIS's device has 1D and 3D texture creators beside its 2D one (vtable slots
  `+0x1e0`, `+0x1e8`, `+0x1f0`, thunks `0x2a39320/40/60`), but no YEBIS code calls the 1D or 3D slot
  of the device, and every YEBIS texture comes through the 2D creator, which the engine follows. All
  three take their memory from one allocator, `0x11e6810`, which six other functions call too, one
  of them (`0x11d7200`) behind the device's method wrappers: likely YEBIS's buffers. Most likely
  these images are YEBIS buffers or other allocations sampled as textures; not proven.
- *Step 1, one build, nothing changed in behaviour:* the allocator hooked (byte-checked, as the
  creators are), each allocation's range and the YEBIS function that asked for it kept; the log's
  named watchers then say which allocation an image lies in and who made it. YEBIS's 1D and 3D
  creators counted (expected 0). One run in the same places names the owner.
  *Built:* both allocators hooked, `0x11e6810` and `0x11e6700` (its other one, for memory given
  data; the same 15-byte prologue checked; `BB_YEBIS_ALLOCS=0`: not hooked; where they differ from
  1.09 only they are left out). Each allocation's range, time and the return address that asked
  for it kept (the newest over an older range replaces it; up to 200,000). A watched image over no
  game resource that faults is named with the allocation under it ("in YEBIS's allocation at ...
  asked for by +..., ... s ago", or "in no allocation of YEBIS's known"), and a new minute line,
  "GX memory, YEBIS's allocations this minute", gives the allocations by who asked (the three
  texture creators named: each allocates through a helper only it calls, `0x11deca0`, `0x11df840`,
  `0x11e1960`, read from the function table; and `0x11d7200`, behind the device's wrappers), the 1D
  and 3D creators' counts, and the faults by who asked for the memory under them. Both allocators
  are called from 13 functions in all.
- *Step 2, the fix, designed from step 1's answer:* that creator followed as YEBIS's textures are
  (its memory, size and release), its images left to the calls that write them (YEBIS's Unmap,
  hooked since beta 9) and checked by the texture net's first lane. Gate: write faults on images
  near zero.
- *Sharpening* (`upscaler.md`, "Sharpening"): one meaning for the slider whatever the upscaler, 0
  as off, off by default, the Linux launcher's 0.5 fallback made 0.20; whether existing settings
  switch once is the tester's call. *Built, as the tester agreed (2026-11-25):* one pass, the
  engine's, after every upscaler and TAA (AMD FSR's own off; `BB_SHARPEN_FSR_OWN=1` for
  comparison), AMD's RCAS on a display-like picture (the HDR scene through AMD's reversible tone
  mapper and gamma 2.0), unblended at AMD's mapping, 0-1; off by default, the untouched old default
  (on at 0.20) switched off once (`sharpen_off_046`). Found while building: AMD's code on the HDR
  scene needs a cap and exact reciprocals (register).
- *The reactive mask's menu line:* "FSR 4 may" replaced by what the running FSR answers (FSR 4.1.2:
  not used), as the startup line already reports it. *Built:* AMD's resource query, asked as the
  context is made, published to the menu (`BbSettings::fsr_reactive`): "FSR 4.1.2 does not read it
  (it says so itself)", "... reads it as its reactive mask", or, before FSR runs, that it shows
  there while FSR runs; in the 8 translated menus too.
- *The tester's run of it (2026-11-25, `4bc9ea19`, engine id 106, RX 9070 XT, FSR 4.1.2 at Native AA,
  AMD's checks on, about 7 minutes, two loads):* AMD's checks found nothing. Sharpening looked better
  and "cleaner" than FSR's own, but 0.20 much weaker than FSR 4's own 0.20 before; the dragged
  slider wrote 1,272 log lines. The scene is almost all below 1 (above 1: 0.01-0.15% of pixels a
  minute, at most 0.29% in a frame; above 4 at most 0.001%; the brightest 2.6-23.3). Write faults
  133, 39 and 99 in three minutes and none in the other four (146-343 a minute in the run before),
  those on images over no game resource (71 and 74) only in the minutes after a load. YEBIS's 1D
  and 3D creators made nothing (as read). The faulting images over no game resource are in no
  allocation of YEBIS's (35-64 a minute; all 15 named: the 64x1/32x1/16x1, 256x256, 32x32, 4x4 and
  1x1 RGBA8 textures and the 64x64-to-4x4 format-9 chain at `0x105eeb...`-`0x105ef7...`, each
  faulting on a write beside it), a few in the tiny allocations one YEBIS function makes by the
  thousand after a load (`0x11ecc30`, 3,000-4,600 a minute, about 200 bytes each; YEBIS's frees are
  not followed, so some of those may be memory handed back and reused). So the owner is not YEBIS.
  YEBIS's allocators take their memory through a function pointer (`0x54b9f38`, called by both and
  by `0x11e65f0`) that the game installs through YEBIS's setter `0x11e61f0`: the game's own GPU
  memory allocator under YEBIS, likely under these textures too.
- *Changed after it (engine id 107, the tester's asks):* the strength a percentage of RCAS's maximum
  (`sharpening`, 0-100%, 50% by default; linear in RCAS's lobe; an old `sharpness` converted); the
  launchers' and menu's tooltips and descriptions with it; the three costs found in the review of
  the first build: the scaled path's sharpening in the copy into the UI image (one pass for three),
  the 1080p path's TAA sharpened in the merge (its own pass not run), and the log's line written
  once a change has held for a second (no formatting each frame).
- *The second run (`64880ba6`, engine id 107) and after it (engine id 108):* AMD's checks clean; the
  sharpening without measurable cost (186-188 FPS off and at 20, 50 and 100% in one spot); faults only
  after the load, as before. The tester: 25% by default, a starting point; the rows say "RCAS" and name
  no vendor, with no line per upscaler. A run at an output other than 1080p is still needed to see the
  scaled path's copy at work ("Upscaler: the UI image is ...").
- *Next for the faults:* follow the allocator behind YEBIS's function pointer: read what the game
  installs there and who else calls it, hook it as YEBIS's allocators are, and name the faulting images
  by who asked for their memory; then step 2 for that owner. *Built as step 1b (engine id 110, the
  tester's go-ahead 2026-11-25; `memory-model.md`):* the game's heap class behind it hooked, its blocks,
  heaps and frees followed, each faulting image named by the block under it, a minute line; the second
  writer turned out to be that heap's free rewriting block headers, not a copy. One run with a load or
  two answers who owns the textures.
- *Step 1c and step 2 (engine ids 111 and 112):* every heap's range from the shared heap core put the
  textures in YEBIS's heap, the heap the game's YEBIS allocator takes from, through YEBIS's third
  allocation path (`0x11e65f0`), which step 1 had not hooked. Step 2 leaves the images over no game
  resource there to YEBIS's calls and the texture net (`BB_WATCH_YEBIS_HEAP=1` watches them), hooks
  that third path to name their maker at registration, and turns the costly research hooks off by
  default (the heap core's about 145 million calls a minute). YEBIS's allocations tell the texture
  cache when YEBIS takes memory there again (the images over the new block marked written), so
  YEBIS's allocator hooks are part of the rule now, not research only.

**Phase C: beta 17, shaders and pipelines (rule 5).**

- Why: beta 15's cold run spent 478 ms translating shaders on the GPU thread in its first minute,
  a 220.8 ms frame after the load; warm runs still translate 36-46 ms a minute in new places. And
  every engine update that changes a file in the GPU cache's identity throws every player's cache
  away: beta 15 did it with a thread count in `vk_pipeline_serialization.cpp`, and the 0.4.6 update
  would do it to everyone (`liverpool.cpp`, `vk_pipeline_cache.*` and that file changed since 0.4.5,
  none in what the cache stores, to be checked).
- Research first: what moving translation into the compile jobs needs (the program cache's lock,
  the translator's memory pools per thread, the shader information a draw needs before its pipeline
  exists, the draws that cannot be left out); the identity narrowed to what the cache stores; the
  catalog decision (HW's own catalogs from the tester's caches, or Lantern's inert seeding code
  removed); optionally AMD's pipeline library for the single pipelines a frame waits for (55-62 ms).
- Gate: the cold run's frames after a load without GPU-thread translation spikes; a build that
  changes no stored format keeps the cache; the warm run unchanged.
- *Research, first findings (2026-11-25, reading only):*
  - *The identity and 0.4.6:* `build.sh` hashes the shader recompiler, all of `video_core/amdgpu`,
    `cache_storage.*`, `serdes.h`, `liverpool_to_vk.*`, the `vk_*pipeline*` files (less the graphics
    and compute pipelines' and the common ones), `pipeline_cache_blob.h` and `vk_object_motion.*`.
    0.4.5's identity is `8e413f35b001886f`, today's `bc1f5b32fde7f850`: 0.4.6 as it stands would put
    every player's cache through a recompile at its first start. The files that changed store nothing
    differently: `liverpool.cpp` (the command processor's label stores telling the caches, betas 12-13),
    `vk_pipeline_cache.*` (the object-motion permutation asked first, 0.4.5 beta 17; the translation
    statistics, beta 8), `vk_pipeline_serialization.cpp` (the start's thread count, beta 15). So the
    identity is broader than what the cache stores; narrowing it (the stored formats' own versions, or
    hashing only the code that writes and reads them and the recompiler) would keep 0.4.5's caches.
  - *A changed identity is a recompile, not a loss:* `start/main.cpp` `ResetStaleGpuCache` runs
    `bb-shader-lab --recompile-cache` on each cache folder from the shader states kept beside it
    (`BB_SHADER_STATES`, since Lantern 0.9.37), and clears a folder only if that fails. Not lossless:
    beta 12's recompile lost 58 shaders and 113 pipeline keys (229 compiles in play against 98).
  - *Translation on the GPU thread in a warm run* is small: 1-3 shaders a minute, 1-2 ms each
    (`64880ba6`); the cost is the cold start (beta 15's first minute: 478 ms, one 220.8 ms frame) and
    after a cache is lost.
  - Next to read: where a draw's translation runs (`PipelineCache::GetProgram` and its callers on
    the recording threads), the program cache's lock, the translator's per-thread state, and what a
    draw needs before its pipeline exists.
  - *Research, read (2026-11-25; the tester: "go ahead with the research"; `memory-model.md`, beta
    17):* every translation runs on stage A (the draw-prep workers give an untranslated draw back);
    a draw needs its translation before its key, its binding or a deferred bind; the workers see the
    rest of the frame while stage A translates; the translator can run on several threads with pools
    of its own (publishing stays on stage A). 0.4.5's caches are valid for 0.4.6 (both fingerprints
    reproduced from git; the four changed files store nothing differently). A rebuild loses the
    shaders without a state and every key naming one.
  - *Designed (for the tester's review):* the cache kept on a new fingerprint when every shader with
    a state translates to the same output (else the rebuild); translations queued by the draw-prep
    workers onto the compile threads, published by stage A; the catalog decision.
  - *Built (engine id 114; the tester: "yes", the catalog later):* `bb-shader-lab --verify-cache` run by
    bb-start before any rebuild (`BB_GPU_CACHE_CHECK=0`: not); the workers' chains of untranslated
    stages queued as jobs on the compile threads, taken or waited for by stage A and published by it
    after its own specialization matches (`BB_TRANSLATE_AHEAD=0`: off; off in safe mode). Runs to read:
    a warm one, then a cold one with the cache folder moved aside.
  - *Part 1 reverted (engine id 119; the tester: "yeah revert it"):* the check compared a shader's
    SPIR-V and specialization, not everything its record keeps (the walker's code, the table plan),
    so an update changing those alone would have kept stale entries; a rebuild now loses nothing on
    the tester's cache. An engine update rebuilds the cache, as before beta 17.

**Before phase D: the double check (the tester asked, 2026-11-27).** The building is done (phase A's
FSR checks, phase B closed by engine id 113, phase C's catalog, splash and measurements), but runs the
phases left open were never made, and a problem they find would mean more building, so they come
before the cleanup:

- **Online with other players, never run on beta 14's protocol** (phase A item 3, "Checks not made"):
  being summoned and summoning, joining another world (the Small Resonant Bell, an invasion). The
  tester (2026-11-27): not tested for 0.4.6; the release notes name it untested.
- **What no run has covered since beta 9** (the memory betas changed how the engine follows the game's
  memory): a boss and character creation. Cutscenes: covered by the FFmpeg runs (engine id 105, the
  tester, 2026-11-27).
- **The tester's asks first (2026-11-27):** a texture mip bias slider in the in-game menu to test the
  upscalers with (one exists: Advanced, "Texture mip bias", -2 to +1, live, with FSR or DLSS; what it
  lacks to be asked), and OptiScaler revisited (the compatibility mode untested since October;
  OptiScaler 0.9.5 has FSR 4.1.2 and XeSS 3.0.2, its Vulkan frame generation only in v10 nightlies).
- **Sharpening at an output other than 1080p** (engine id 107's one-pass copy into the UI image, never
  seen at work: "Upscaler: the UI image is ...").
- **Beta 17's gate, to declare with the tester:** the cold start (a fresh folder: the catalog seeded,
  its pipelines built, the splash) and the warm runs read in 121-125's logs; no translation spikes on
  the GPU thread in them.
- **Optional, the tester's call to run or drop:** phase A's A/B (`BB_LOAD_UPLOAD=0 BB_COPY_NOTICE=0`;
  the 2 s first frame has not come back since beta 15), beta 12's exact `m34` case, beta 11's
  `BB_IMAGE_OWNERS=0` A/B.

**The OptiScaler audit (2026-11-27; the tester: "audit it, we've done a lot of work and never addressed
it since").** The compatibility mode (0.9.37 beta 7, 2026-10-22; last touched 2026-11-03): OptiScaler
found by a loaded module exporting NGX's Vulkan entry points (OptiScaler.ini beside it for a module
named like the driver's core); with it on, the Vulkan instance and device made on a thread of their
own, DLSS's NGX calls under the queue lock, and async submission off while its frame generation is on.
OptiScaler now: 0.9.5 (FFX SDK 2.4 with FSR 4.1.2, XeSS 3.0.2), no frame generation on Vulkan; v10
nightlies only have it, natively.

- **New since then, a likely fault:** OptiScaler installed as `winmm.dll` or `version.dll` beside the
  engine is loaded by every program there that imports those: `bb-shader-lab` (links winmm) and, through
  SDL3 (which links winmm and version), `bb-splash` and `bb-gpu-capabilities`. Since engine ids 121-122 the
  lab and the splash run at every start: OptiScaler starts in three processes it was not made for (its
  hooks in the splash's Direct3D 11 window, its `OptiScaler.log` written by each, a lab that fails
  leaving the GPU cache started again). Fix: those programs take winmm and version from the system
  folder only.
- **Since October, untested:** (1) DLSS needs NVIDIA's NGX core from the NVIDIA driver's own folder
  (`vk_dlss.cpp` `LoadCore`): on AMD none, so DLSS is never offered and OptiScaler's DLSS inputs cannot
  be used there (on AMD it would add XeSS only; FSR 4.1.2 the engine runs itself). (2) OptiScaler may
  call `vkDeviceWaitIdle` in its NGX calls (held under the queue lock), but the readback queue
  (`FastReadback`, `buffer_cache.cpp`) submits without that lock: every queue must be held for it.
  (3) Corrected (the tester: OptiScaler is installed as winmm.dll or dxgi.dll): both load in time. SDL's
  video start (the game window, before the Vulkan instance) loads `DXGI.DLL` by name
  (`SDL_windowsvideo.c`), from the engine's folder first, so `Detect` finds OptiScaler as dxgi.dll too.
  The helper programs' fault above then covers dxgi.dll as well (SDL in the splash and the capabilities
  check; the splash's Direct3D 11 renderer loads it too). (4) The texts on its frame generation describe 0.9's
  D3D12 bridge; v10's is native. (5) The engine's own AMD FSR (0.4.4 beta 27, after the mode) and
  OptiScaler's FSR input hooks: untested together. (6) The game window hidden until its first frame
  (122), HDR output and the 480 Hz pacing: untested with its frame generation.
- **d4r (the tester, 2026-11-27):** NVIDIA's DLSS (Super Resolution; Ray Reconstruction and frame
  generation experimental) on AMD RDNA2-4 through OptiScaler (shipped as `dxgi.dll`: OptiScaler
  10.0.0-pre1 or a nightly, with `d4r_boot.dll`, a `d4r` folder with NVIDIA's DLLs,
  `d3d12.dll`/`d3d12core.dll`). The NVIDIA GPU the game is shown is OptiScaler's spoofing (its
  `[Spoofing]` keys: DXGI on by default on AMD and Intel, Vulkan off by default), which d4r relies on
  and its package may turn on (the tester, 2026-11-27). Made for DirectX 12 games; its nightlies run Vulkan
  games through a native backend ("vkhip"; noted on RDNA3, Ray Reconstruction on RDNA4). For the engine:
  DLSS takes NGX from NVIDIA's driver only (`LoadCore`), so on AMD it never starts and OptiScaler gets no
  DLSS call (the launcher offers DLSS anywhere; the engine falls back to AMD FSR). Needed: with OptiScaler
  loaded, NGX taken from its module. A risk to check: OptiScaler's Vulkan spoofing, if turned on (d4r's
  package may), would steer the engine's vendor-dependent choices (AMD's workarounds, the shader profile and the cache, AMD
  FSR's availability); the engine needs no disguise once NGX comes from OptiScaler.

**The OptiScaler rework, designed for the tester's review (2026-11-27; the tester: "it's clear that
OptiScaler support needs a rework for us, whether it's for OptiScaler itself or users wishing to use
tools like this").** OptiScaler's docs (README, OptiScaler.ini, Spoofing, Frame Generation Options,
Manual Installation; v0.9.5's notes): installed as dxgi.dll (preferred), winmm, d3d12, dbghelp, version,
wininet, winhttp or an .asi; on Vulkan it takes a game's DLSS calls (`EnableDlssInputs`, hooking
nvngx), FSR 2 Vulkan calls (`UseFsr2VulkanInputs`); it outputs FSR 2.1/2.2, FFX (FSR 2.3/3.1), XeSS,
FSR 4 through Direct3D 12 interop (native Vulkan FSR 4 still in progress) or DLSS (`VulkanUpscaler`);
Vulkan GPU and extension spoofing off by default (`Vulkan`, `VulkanExtensionSpoofing`; which fields
they change is not documented); its menu on Insert (`ShortcutKey`); frame generation on Vulkan only
Nukem's DLSSG (needs the game's own DLSS-G calls) and, in v10 nightlies, its own. Tools such as d4r ride
on it: DLSS calls in, their own work out. So one channel serves both: the engine's DLSS calls.

What blocks it today, from the code: DLSS starts only with NVIDIA's NVX extensions on the device
(`IsDlssCapable`) and NVIDIA's NGX core from the driver's folder (`LoadCore`); on AMD neither, so
DLSS never starts and OptiScaler gets nothing (the launcher offers DLSS on any GPU; the engine falls
back to AMD FSR). The helper programs load OptiScaler too. The readback queue is outside the lock its
`vkDeviceWaitIdle` needs. Its menu key is ours.

Principles: one channel (the engine's DLSS calls to OptiScaler's module when it is there, on any GPU);
the engine keeps seeing the real GPU (no spoofing needed, and the engine's choices are made from the
driver's identity, `driverID`, as the shader profile already is); OptiScaler only in the game's own
process; everything it needs from the engine done for it; the player told plainly what runs.

- **E1, DLSS through OptiScaler:** with OptiScaler loaded, NGX is taken from its module (the one
  `Detect` found), on any GPU; the NVX-extension requirement and the driver's core are NVIDIA's own
  path only. DLSS is available as OptiScaler answers (`SuperSampling.Available`). The parameter self-test
  (`ParameterAbiOk`, custom keys) kept, a failure there reported as OptiScaler's.
- **E2, the real GPU:** the engine logs vendor, device and driver identity and says when they disagree
  (an NVIDIA vendor ID on AMD's driver: spoofed), and keeps its choices on the driver's identity; the
  driver cache's identity (vendor, device, driver) taken from what spoofing leaves alone, so turning a
  spoof on or off does not throw the driver's cache away. What OptiScaler's Vulkan spoofing changes
  (its docs do not say which fields) is read from the test run's log, with d4r's settings.
- **E3, every queue under the lock** while OptiScaler is loaded: the readback queue's submits take the
  queue lock as the graphics queue's and the presents do.
- **E4, detection and report:** the module and version, the name it was installed as, OptiScaler.ini's
  `VulkanUpscaler`, spoofing keys, `ShortcutKey` and frame generation, and d4r (its boot DLL or folder):
  one block in the log, the same in the in-game menu's OptiScaler section.
- **E5, the Insert key:** both menus open on it by default. The tester's call: our menu moves off Insert
  while OptiScaler is loaded with Insert (L3+R3 and another key stay), or OptiScaler's key is left to the
  player with a warning.
- **E6, frame generation:** the one submit thread kept while its frame generation is on; the texts say
  what is true now (none on Vulkan in 0.9.5 but Nukem's, which needs DLSS-G calls the engine does not
  make; v10's untested); its pacing and UI handling not designed for (after 0.4.6, if wanted).
- **E7, the in-game menu with OptiScaler:** the DLSS rows say the upscaler that runs is chosen in
  OptiScaler's own menu (its key named); a UI change, the tester's review.
- **H1, the helper programs apart:** `bb-splash`, `bb-shader-lab`, `bb-gpu-capabilities` and
  `bb-engine-assets` move to `engine/out/tools/` with their own copies of the libraries they need, so a
  DLL put beside the game (`engine/out`) is never theirs: Windows takes a program's own folder first
  for every DLL it loads, and SDL loads winmm, version and DXGI. Their callers (bb-start, the engine's
  `RunTool`, the launcher's FSR versions and cache export, run.sh, build.sh, both packages) follow; an
  update removes the old copies from `engine/out`. This also keeps the launcher's GPU check
  (`bb-gpu-capabilities`) from seeing a spoofed GPU.
- **L1, the launcher:** OptiScaler and d4r found in `engine\out` shown on the upscaler's settings (and
  DLSS named "through OptiScaler" on AMD); OptiScaler's files put beside the launcher instead (the
  package's top folder) named as misplaced; a UI change, the tester's review. **L2:** the crash report's
  texts made current.
- **D1, a player's guide:** OptiScaler or d4r into `engine\out` beside `bb-probe.exe` (not beside the
  launcher), as `dxgi.dll` or `winmm.dll`; DLSS chosen in the launcher; OptiScaler's upscaler in its
  own menu; spoofing left off; frame generation not supported yet; how to remove it. Windows only (the
  Linux build is native: OptiScaler is for Windows programs).
- **T1, tests:** native tests for the ini reading; the tester's runs: OptiScaler 0.9.5 as dxgi.dll with
  DLSS chosen (its output FSR 4, then XeSS), d4r's nightly (DLSS on the RX 9070 XT), each with a load
  and the warm-up; the helpers' isolation seen (OptiScaler's log written by the game only), the key, HDR.

Order: H1 and E3 (faults whatever is decided), then E1, E2, E4, E6, then the tester's choices (E5, E7,
L1) and D1, then T1. Not in it: OptiScaler's frame generation, its mip bias override against ours, a
launcher installer for OptiScaler or d4r.

The tester's calls (2026-11-27): E5 "don't do anything about it" (both menus stay on Insert); the
wording of E7, L1, L2 and D1 shown before it is built ("sure"); "let's focus on cleaning up and making
sure OptiScaler will work and that we are optimal, then we'll talk frame generation and everything else".

**Built, engine id 126:**

- **E1:** `OptiScaler::DlssThrough()` (loaded, its module found, `EnableDlssInputs` not false): the
  upscaler makes DLSS on any GPU and `vk_dlss.cpp` takes NGX's entry points from OptiScaler's module (its
  reference, never freed); NVIDIA's NVX extensions and driver core stay NVIDIA's own path. Its failures
  are named as OptiScaler's; no DLSS file version is claimed (`dlss_through_optiscaler` for the menu).
- **E2:** "GPU: identity: vendor, device, driver id, driver version", and a line when the vendor ID, the
  driver id and an AMD-only extension (`VK_AMD_shader_core_properties`) disagree: a spoof. What
  OptiScaler's Vulkan spoofing changes is still to be read from the tester's run; if it changes the
  driver id too, the engine's choices (the shader profile) follow it, and the guide says leave it off.
  The driver cache's identity left as it is: taking it from fields spoofing leaves alone would rebuild
  every player's driver cache once, for players who turn spoofing on or off.
- **E3:** the readback queue's submit under the queue lock with OptiScaler loaded (the graphics queue's
  submits, the presents and the device waits already were); its fence wait outside it.
- **E4, E6:** OptiScaler.ini read in one place (`optiscaler_ini.h`: `VulkanUpscaler`, `EnableDlssInputs`,
  `[Spoofing]` Vulkan, VulkanExtensionSpoofing and Dxgi, `FGOutput` or `FGType`); d4r named when its
  boot DLL or folder is beside it; the log's OptiScaler block says where DLSS goes, OptiScaler's Vulkan
  upscaler, its spoofing, and its frame generation as not supported yet. The crash report reads the new
  frame-generation line and the old.
- **H1 (undone in engine id 129, the tester's call; see the register):** `bb-splash`, `bb-shader-lab` and `bb-gpu-capabilities` in `engine\out\tools` on Windows
  (`BbStartup::ToolPath`, `Paths.Tool`, bb-start's splash; bb-start removes an older package's copies;
  build.sh builds them there). `bb-engine-assets` stays beside the engine: it links zlib and shell32
  only, none of the DLL names OptiScaler takes. Linux unchanged. The GPU cache's identity changes
  (`vk_pipeline_serialization.cpp`): players' caches are translated again once (a few seconds).
- **T1:** `optiscaler-ini-test` (the shipped ini, a player's, both frame-generation keys, keys of the
  same names in other sections). The tester's runs still to come.
- The tester's review of the drafts (2026-11-27): "Fine for the crash report, everything else is mostly
  unnecessary. Mark it, no need to do it right now". **L2 approved, built in engine id 130:** with OptiScaler's
  frame generation set, "…its frame generation set ({fg}), which the engine does not support yet. Set
  Frame Generation to none in OptiScaler's menu, then play again." (today's text points at a launcher
  frame generation that does not exist); 0xC0000135, "The engine could not start: a DLL it needs is
  missing from engine\out. Reinstall the package to put it back."; the OptiScaler device-lost text
  without the switch (done in engine id 128). **E7, L1 and D1 dropped** (the menu's OptiScaler lines stay
  as they are).

**Frame generation, back on the table (2026-11-27), then deferred the same day to the last item after
0.4.6 (Decisions).** The tester: "it's not for me honestly, people are
requesting it", "it's the nVidia users that requested it. But we can start with AMD then take it from
there." NVIDIA's own (DLSS Frame Generation) is offered only through Streamline, with Reflex required,
and brings back what removed Streamline in 0.4.4 beta 28 (NVIDIA's Vulkan driver presenting through
DXGI, V-Sync held to two frames a refresh); RTX 40 and 50 only, and neither of the tester's cards runs
it. AMD's (FidelityFX SDK 2.4, `amd_fidelityfx_framegeneration_vk.dll` beside the upscaler's DLLs
already shipped) runs on any vendor's GPU and can be tested on the RX 9070 XT. Order: AMD's first,
designed for the tester's review (research under way: AMD's Vulkan frame generation API, the engine's
present path); NVIDIA's after, as its own option.

**AMD's frame generation, designed for the tester's review (2026-11-27).** From AMD's FidelityFX SDK
v2.4.0 (its docs `frame-interpolation-api.md`, `frame-interpolation-swap-chain.md`,
`frame-interpolation-ml.md`, the headers `ffx_api_framegeneration_vk.h` and `ffx_framegeneration.h`,
its FSR sample and Cauldron2's Vulkan device and swapchain) and the engine's present path.

What AMD's Vulkan frame generation is: a replacement swapchain. The engine creates AMD's swapchain
(`ffxCreateContextDescFrameGenerationSwapChainVK`) instead of its own and calls AMD's replacements for
acquire, present, images and HDR metadata. Each real frame the engine records a "prepare" (depth,
motion vectors, camera, jitter, frame time, a reset flag) and hands its finished frame to present; AMD's
swapchain makes the in-between frame from the last two, composites the UI on both, and paces the
presents itself on two threads of its own, on queues of its own (present, image acquire, async compute).
A mode without the replacement exists but is undocumented and loses AMD's pacing: not used. Versions:
FSR 3.1 frame generation (60 FPS input or more) on any GPU, FSR 4's (30 FPS input or more) on RX 9000 with
Windows 11; AMD's loader picks the newest the GPU runs, as for the upscaler. Licence: the DLL is under
the SDK's MIT-style terms (its notice shipped, as for the upscaler's). Windows only (no Linux build).
GPU memory at 1080p about 170 MB. Not stated by AMD: support on NVIDIA and Intel (no restriction
either; its sample "can GPU-crash on NVIDIA", a known issue).

The design (the parts, in the order they would be built):
- **G1, the files:** `amd_fidelityfx_framegeneration_vk.dll` fetched with the upscaler's two
  (`tools/fetch_amd_fsr.sh`, AMD's hash), AMD's frame-generation headers vendored with its API headers.
- **G2, the queues:** with frame generation chosen, the device is made with the three extra queues AMD's
  swapchain needs (a presentable one besides ours, an image-acquire one, an async compute one), picked as
  AMD's sample picks them; none to be had: frame generation unavailable, said in the log and the menu.
  Every queue of ours stays under `Scheduler::submit_mutex`; AMD's are its own, so the engine's device
  waits become AMD's "wait for presents" plus a wait on our queue (`vkDeviceWaitIdle` needs every queue
  held).
- **G3, the swapchain:** `Swapchain` makes AMD's when frame generation is on, and goes through AMD's
  functions for everything after (acquire, present, images, HDR metadata, recreate in place on a resize,
  destroy in AMD's order). Off: the engine's own swapchain, as today.
- **G4, each frame:** the prepare from the temporal upscaler (it already holds depth, motion vectors in
  render pixels without jitter, the camera, the jitter and the camera-cut reset), on both its paths
  (1080p and scaled); frame IDs one a real frame, a reset at camera cuts, loads and the menus; the frame
  time. It needs the temporal upscaler running (FSR, DLSS or TAA): with the game's own AA alone there are
  no motion vectors, and frame generation is off.
- **G5, the UI:** the game's HUD is in the frame, so AMD is given the frame without it (the HUD-less
  colour: a copy at the game's first UI draw, which the scaled path already has and the 1080p path takes
  as it does for native HDR): it tells AMD which pixels are HUD, so the HUD is not smeared. Our own menu
  and FPS counter go into a UI image of their own, registered with AMD's swapchain and laid over every
  frame, real and generated (they then update at the real rate).
- **G6, pacing:** AMD's swapchain paces the frames it shows; the engine paces the real ones at half the
  output rate (AMD: on Vulkan the game's own frame limiter keeps the CPU from running ahead). The FPS
  limit means the output rate (120: 60 real frames); V-Sync on caps real frames at half the refresh, as
  AMD documents; the vblank lock is off with frame generation; the FPS counter shows both rates. The game's
  own timing never sees the generated frames: its frame pacer, the frame-rate fixes and the physics run
  at the real rate, so a fixed rate chosen with frame generation (120) runs the game and its fixes at
  half (60). Uncapped, the fixes that follow each frame's time are right at any real rate; the few set
  once (frame counts and constants in code, `FRAME_VALUE`/`FRAME_COUNT`, the cloth scale) are set for
  120, so an uncapped output of 240 with frame generation puts the real rate where those are exact.
- **G7, HDR:** AMD takes PQ (HDR10) and scRGB swapchains with its HDR flag: the HUD-less copy encoded as
  the frame is. After SDR works.
- **G8, settings and reports:** a launcher choice (Frame generation: Off, AMD FSR; read at start, the
  swapchain being made then) and a live on/off in the in-game menu when it started on; the log names the
  version AMD's loader picked, the queues and the rates; off with OptiScaler loaded (it hooks the same
  swapchain); the crash report names it.

Conflicts and risks: the game's HUD may still show artifacts where the HUD-less copy cannot tell it
apart (moving HUD elements); latency of about one real frame (Anti-Lag 2 through `VK_AMD_anti_lag`
a later step); below 60 real FPS (FSR 3.1's) the in-between frames get worse, AMD says turn it off; on
NVIDIA unproven until an NVIDIA player tests it, so the first NVIDIA run is the gate before it is
offered there. NVIDIA's own (DLSS Frame Generation through Streamline) stays a design of its own, after.

The tester's calls before it is built: the settings (G8: a start-time choice in the launcher with a live
switch in game), the FPS limit meaning the output rate (G6), SDR first and HDR after (G7), off with
OptiScaler (G8).

**Phase D: the release candidate.**

- **Settled, engine id 146 (2026-11-28; the tester: "1. Fine ... 4. fine, just not the vsync point.
  proceed."):** betas 18 to 21's measurement switches removed with the paths they kept (`BB_ENGINE_PARK`,
  `BB_PENDING_TABLES`, `BB_PENDING_FILTER`, `BB_FRAME_POOL`, `BB_STATS_EVERY_PACKET`, `BB_PIPE_HANDOVER`,
  `BB_PREP_HANDOVER`, `BB_SUBMIT_QUEUE`, `BB_LOCK_INHERIT`, `BB_RAISE_ON_WAIT`, `BB_STATS_USAGE_EVERY`,
  `BB_PIPE_COUNT`, `BB_CUT_IN_PASS`); engine id 139's fence timing research and beta 16's scene-light
  measurement (`scene_range.comp`) out. Kept: `BB_THREAD_ROLES` and `BB_RUNTIME_SYNC` (both now off in
  safe mode, start/main.cpp and run.sh), `BB_TEST_CPUS`, `BB_GPU_THREAD_PRIORITY`, `BB_BREADCRUMBS`,
  `BB_TEXTURE_NET` (it found 3 small untold writes in engine id 140's log). The log pass: the minute lines
  without their beta tags, "GX research this minute" renamed "GX this minute", beta 10's "kept because used
  just before" label reworded ("because a draw used them just before the new resource was made") and its
  "today's guesses it would replace by retiring" prefix dropped. V-Sync's text left as it is (the tester).
  The GPU cache identity changed (`0b85032af81d0468`).
- **Settled, engine id 130 (the tester: "Use your own judgement ... Consider all angles"):** none of
  them is in the launcher (Extra variables and safe mode only). Removed, each default proven and its other
  value a test or a step back nothing needs: `BB_COPY_HOLD`, `BB_COPY_MERGE`, `BB_TAKE_EARLIER_WRITES`
  (with its test path and the map that told earlier writes apart for a log count), `BB_LABEL_CHECK` (the
  fix stays), `BB_CPU_SETS`, `BB_WATCH_YEBIS`, `BB_WATCH_SCALEFORM`, `BB_DMA_TELLS_TEXTURES` (on, kept),
  `BB_SHARPEN_FSR_OWN` (with AMD FSR's own sharpening path), `BB_TARGET_POOL` (`BB_EMPTY_SURFACES=0` turns
  it off too), `BB_WATCH_GAME_TEXTURES=targets`; and the owner rule's comparison count with the old
  guesses (beta 11's, done). Kept for safe mode: `BB_EMPTY_SURFACES`, `BB_WATCH_GAME_TEXTURES=1`,
  `BB_IMAGE_OWNERS`, `BB_WATCH_GAME_BUFFERS=1`, `BB_PIPELINE_BURST`, `BB_LOAD_UPLOAD`, `BB_READY_SURFACES`,
  `BB_COPY_NOTICE`, `BB_TRANSLATE_AHEAD`, `BB_VRAM_MANAGER` (Use less VRAM's too); safe mode's list without
  `BB_TARGET_POOL`. Kept for troubleshooting: `BB_GX_FOLLOW=0` (0.4.5's texture handling in one go),
  `BB_GX_RESOURCES=0`, `BB_SPLASH=0`, `BB_SHADER_CATALOG=0`, and `BB_TEXTURE_NET` until the performance
  work decides the net (slow, and it has found nothing). The approved crash-report texts built with it.
- The switches settled with the tester: every 0.4.6 switch (`BB_EMPTY_SURFACES`, `BB_TARGET_POOL`,
  `BB_WATCH_GAME_TEXTURES`, `BB_TAKE_EARLIER_WRITES`, `BB_IMAGE_OWNERS`, `BB_WATCH_GAME_BUFFERS`,
  `BB_LABEL_CHECK`, `BB_PIPELINE_BURST`, `BB_CPU_SETS`, `BB_LOAD_UPLOAD`, `BB_READY_SURFACES`,
  `BB_COPY_NOTICE`, `BB_GX_FOLLOW`, `BB_GX_RESOURCES`, `BB_VRAM_MANAGER`, betas 16-17's), and
  0.4.5's `BB_COPY_HOLD` and `BB_COPY_MERGE`: kept as troubleshooting switches or removed with their
  old paths; safe mode's list to match.
- Beta 16's research hooks off or out before the release: YEBIS's allocators (`BB_YEBIS_ALLOCS`) and
  the game heap's allocate and free methods (`BB_GAME_HEAP_ALLOCS`, on every allocation and free of that
  heap, with a lock and a map update each: far hotter than YEBIS's), and the scene-light measurement;
  their cost read first in the tester's run (the heap line's blocks made and freed a minute, frame times
  against a run with `BB_GAME_HEAP_ALLOCS=0`). The builder session's point (2026-11-25). The heap
  class's hooks showed no measurable cost (`498dc4e2`); the heap core's (`BB_GAME_HEAP_RANGES`) did; both
  off by default since engine id 112. Engine id 113 ("YEBIS by its calls") removed them, the update and
  Map hooks, the allocation records and the rebuild research; YEBIS's allocator hooks stay (the pool rule
  depends on them) with no switch. `BB_WATCH_YEBIS` and `BB_DMA_TELLS_TEXTURES` to settle with the tester.
- The small-card run (`BB_VRAM_TEST_BUDGET_MB=3500`, the VRAM manager on); its unbind waits row. Left
  for now (the tester, 2026-11-28).
- The NVIDIA checks (DLSS, part 3's time, the 8 GB budget) if the RTX 3070 Ti is at hand, else
  named as untested on NVIDIA in the release notes. Left for now (the tester, 2026-11-28).
- The tester's open calls: V-Sync's text when AMD's driver lacks the mode chosen (not for 0.4.6, the
  tester, 2026-11-28); the catalog (if not settled in phase C); the label wording pass (done, engine id
  146). (Sharpening's default, pinned 2026-11-24,
  was decided and built in beta 16: off, 0 as off, the same strength under every upscaler.)
- Docs: release notes, `engine-map.md`'s memory parts, `gpu-memory.md`'s status, `memory-model.md`'s
  "Where it stands", this plan. Done with engine id 146.
- The release-candidate run: the usual route with loads, a boss or a cutscene if possible, online;
  then 0.4.6 with its engine id. Done by the tester (2026-11-28: "Already done"; the 0.4.5 against 0.4.6
  runs `20261128_030439` and `_030936`).

**Outside the track:** the VRAM held after closing the game (the tester's Task Manager figures);
HW's name to The Hunter's Dream (when the team is asked); after 0.4.6: the performance and features
lists below, Linux. (The smaller FFmpeg was moved up and done, 2026-11-25.)

### Waiting on the tester

- **Beta 12's last gate:** met in kind by beta 13's `m33` frame (287 MB uploaded; 1.5 ms of
  protecting over 2,007 pages, against 23-25 ms over about 100,000). The exact case, `m34`, the
  Hunter's Dream, then straight back to `m34` (beta 10's 3.83 and 3.85 s loads), is still not run:
  with another area between (the tester's `e4fc8e33`), the return loads as a first entry (3.11 s,
  worst frame 19.1 ms). Optional now.
- **Not covered by any run since beta 9:** a boss, a cutscene, character creation, online play
  (the sampling net is the check there).
- **Optional, beta 11's A/B:** the same route twice, as shipped and with `BB_IMAGE_OWNERS=0`, to put
  a number on the VRAM difference the tester saw.
- **Run C** (the shader cache cleared, the same route), before beta 15 only.
- **Beta 15, part 3:** a run with a second load (the Dream and back, or a lantern): the first runs
  (2026-11-24) each had one load, so nothing was learned before it and no surface was made ahead.


## Closed since 0.4.4

- **Lamp and candle flicker (B14):** looked at again at 240 FPS and barely told from 30. Option C
  (the light module held to 30 steps a second) stays written down for a high-refresh report.
- **Online (two invasions, 2026-11-03):** the room, the join, the hole punch, traffic both ways
  and both leaves worked at 60 FPS. A travel started as an invader arrived held its loading
  screen 26.7 s until the game ended the session, which is the game's own handling. Four of five
  players never answered the probes; the game also connects to players whose signs and ghosts it
  shows, and the relay is the server's choice.
- **Beta 15's burst test raced at its start (found building beta 16, 2026-11-24):** with the burst
  thread asleep before the standing thread, the test's first job went to the burst thread and no
  burst ended in time (every run on a 4-processor machine). The queue was right; the test now waits
  for the first job to run before starting the burst thread.
