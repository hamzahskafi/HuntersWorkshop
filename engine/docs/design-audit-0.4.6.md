# Hunter's Workshop engine: design audit

> **Review notes (2026-11-28, before this was filed).** An independent, read-only audit of the
> released 0.4.6 code, written for the project owner and kept as it was delivered except for the
> paths of its working files. Checked against the code and logs on review:
> - Confirmed: occlusion is off by default while `vk_occlusion.h` still says "default on" (X3, P3);
>   the quit path saves the pipeline cache, leaves the co-op room and ends the process without
>   looking at a save in progress (`bbgpu.cpp:440-507`; R1; that saves are written in place was
>   not re-checked); 323 switches (X1); the minute report's frame (S4): in `0efb31b7` the
>   statistics windows right after a minute report have worst frames of 16.5, 18.0 and 18.9 ms
>   against 7.8-11.9 ms in the others.
> - Corrected: "682 programs of the 13,277 the game creates" (S1, step 4) sets unlike numbers side
>   by side. 13,277 is the game's shader create calls in one minute, repeats included
>   (`gx_resources.cpp:1035`, counted per call), not its distinct programs. The catalog's coverage
>   point stands; the ratio and the step 4 build-time guess based on it do not.
> - The latency figures of S2 and step 1 are a model (`fifo_sim.py`), not a measurement: S3 says
>   why no log can show them yet.
> - Corrected (2026-12-24, while fixing it): S5's third of a core is not the ticks' "timer, then
>   a spin". That spin is about 0.05 cores: the same logs have "pacing 1 thread 0.06 cores" at
>   470 FPS, where a flip ends nearly every wait early, against 0.32 at 235 FPS. The rest is the
>   flip thread's wait for a flip before each tick: a condition variable's timed wait, which on
>   Windows counts whole milliseconds (libc++ passes the time left rounded down, 0 under 1 ms)
>   and so busy-loops through the last one. It runs with a frame limit too (the uncapped
>   preset's 240 FPS), which "0.02 at the 60 cap" does not show. Fixed in 0.4.7 beta 2.


Audited: `/home/user/HuntersWorkshop/engine` at `7a57f01` (2026-11-28). That is the released 0.4.6
(`origin/main` `f380068`) plus two documentation files; the code is the release's
(`git diff origin/main HEAD` touches no source). Read-only: nothing in the repository was changed.
Evidence is cited as `file:line`, as a log by its upload prefix (`0efb31b7` = the 146 run of
2026-11-28 04:04), or as a commit. Numbers are **measured** (from a log or a project document that
quotes one), **simulated** (my model, script in `design-audit-0.4.6/`) or a **guess**; each says which.

---

## 1. Summary for the owner, in plain words

**What you have.** The engine is no longer a generic emulator on the CPU side, and it is very good
there: the game's code runs directly, calls into the engine without any translation layer, and the
recent thread work (betas 18 to 21) is careful and measured. On your PC it runs 200 to 240 FPS at
1080p, up to a third faster than Lantern, with clean logs. Most of what you could still measure on
your own PC has been squeezed.

**Where it is still an emulator.** The graphics side still works the emulator way underneath:
the game writes PS4 GPU commands, and the engine reads them back one at a time on one thread,
hands them to a second thread, which hands them to three more. The game prepares its drawing on
several threads; the engine squeezes all of it through a single file. In the new area of your main
save that single thread was 98.6% busy and held the game to 161 FPS while the game's own main
thread and the GPU had room left (`0efb31b7`). The engine also uses more processor than the game
itself (4.2 cores against 3.4 in that run). On your 14-core CPU that is hidden; on a 6-core CPU it
is the frame rate.

**The five things I would fix, in order of what a player feels.**

1. **Shaders still compile during play for everyone who is not you.** The shipped catalog holds
   what your own play has drawn: 682 shader programs. The game creates 13,277. A pipeline seen for
   the first time costs about 51 ms on your card (your own measurement), 100 to 300 ms on a cold
   NVIDIA driver. Your logs are smooth because your cache is full; a new player's are not. The fix
   is structural and your own measurement points at it: build every shader's parts ahead of time
   and link them at the draw (the link measured 0.0 ms). The reason it was rejected, the shared
   descriptor slots, goes away if shaders read their textures and buffers by index and address.
   (A shader variant nobody has seen would still cost about half of today's stall; the lab can
   count how many of those remain before any engine work.)
2. **Frame timing runs on an invented clock, not on the display.** The game paces itself with its
   own timer, the engine adds a second one, and neither listens to the monitor. The game never asks
   for the vblank signal the engine spends a third of a core producing at 480 Hz. With V-Sync on an
   AMD card (which gets FIFO, because Mailbox is not offered) a monitor that runs a hair slower than
   the cap makes frames pile up: my model of the code's queues gives about 100 ms from input to
   screen at 60 Hz instead of about 17. Your own 60 FPS run did not show it (your display is not
   slower than the cap); many players' displays are. Nothing in the engine measures this today.
3. **One serial thread sets the frame rate** (above). The planned "stage B on two threads" makes
   the single file longer. The better shape is to translate each of the game's command buffers on
   its own worker, in parallel, the way the game produced them.
4. **The game's own occlusion culling is switched off.** By default every visibility question the
   game asks is answered "visible", so the PC draws objects the PS4 skipped. That is extra work on
   exactly the thread that is the limit. It was turned off because objects popped in late; it has
   not been measured at today's frame rates, where the same lag is a fraction of the time.
5. **Small things with real edges:** closing the window, or the engine's own Quit to Desktop, ends
   the process without checking whether the game is in the middle of writing your save; once a minute a memory report runs on the frame
   thread and that minute's worst frame comes with it (15 to 30 ms against 7 to 10, in three release
   logs); at outputs other than 1080p the upscaler runs after the game's tone mapping, which is not
   what AMD and NVIDIA ask for; and there are 323 `BB_` switches, with a "safe mode" that flips 29
   of them back to an older engine nobody tests any more.

**What is already as good as it can be:** how the game's code is loaded and run, the threads'
sleeping and waking, reading the game's per-frame data where it lies, loading times (1.8 to 3.8 s,
the disk 1% of it), and the discipline of measuring before deciding.

**The perfect engine** keeps today's CPU side, and replaces the pipeline of serial translation
stages with three ideas: one clock (the display's), nothing compiled in play (every shader part
built ahead, pairing-independent), and the game's parallelism kept (one worker per command buffer,
binding reduced to data). Section 6 lays out seven steps; the first costs days and has no risk.

---

## 2. The engine as it is

### 2.1 Shape

| Piece | What it is | Where |
|---|---|---|
| `bb-start` | Checks the game is CUSA03173 1.09 by hash, links the eboot and its two system modules into one flat boot image (reused when nothing changed: 0.1 s), merges mods, compiles patches (frame rate table, heaps, community patches), sets the switch groups, starts the engine | `start/main.cpp`, `start/prepare.cpp:16-20`, `start/patches.cpp` |
| `bb-probe` | The engine process: loader, runtime (C), GPU library (C++, static on Windows) | `src/probe.c`, `src/runtime_*.c`, `gpu/` |
| `bb-splash` | Splash until the first frame | `gpu/splash/` |
| Launcher | .NET, outside this audit's scope | `../launcher` |

### 2.2 The CPU side: native, and close to ideal

- **Loading.** A flat image with segments, relocations and imports by NID; an import resolves to a
  native function with the System V ABI (`__attribute__((sysv_abi))`), so the game calls the
  engine with a plain `call`, no thunk (`src/runtime.h:28`, `src/probe.c:1056-1070`). An import the
  engine does not implement is a trap that stops with its name (`probe.c:120`): narrow by design,
  one game.
- **Thread-local storage.** The game's `mov rax, fs:[0]` becomes one load from a TEB TLS slot,
  patched in place at 17,127 sites (`probe.c:634-679`; log `0efb31b7` line "Guest thread pointer
  reads"). This is as cheap as TLS gets.
- **Threads and locks.** Each game thread is a host thread with a FreeBSD-style TCB kept below
  1 TiB because the game packs pointers into 40 bits (`runtime_thread.c:83-90`). Mutexes are SRW
  locks with owner and depth; semaphores and read/write locks were rebuilt in beta 18 on a parking
  word, one wake per hand-off (`runtime_sema.c:1-14`, `host_sync.h:76-118`). Sleeps use a
  high-resolution timer plus an adaptive spin (`runtime_host.c:90-143`).
- **Memory.** A full PS4 virtual memory model over one pagefile section with a second "backing"
  view (`runtime_memory.c:1-5`, `:732-738`). Needed: the game's 40-bit pointers and its own heap
  code depend on it.
- **Floating point.** The game's threads run with the PS4's MXCSR and x87 state
  (`probe.c:1101`). Intel's approximate reciprocal instructions still differ from the PS4's AMD
  CPU; one place where the game's logic depends on it is patched (`scripts/patches.py:281-286`).
- **Thread roles.** Every engine and game thread has a role (Pacing, Chain, Frame, Assist,
  Background, Audio, Service) mapped to priority, QoS and CPU sets in one module
  (`gpu/shim/bbport_roles.cpp:45-68`).
- **Game fixes at the source.** The fork-join spin, job list nodes, FMOD's ring, render pool sizes
  are patched in the game's own code (`gpu/shim/engine/game_fixes.cpp`, log line "Engine: Game
  fixes").

### 2.3 The GPU side: a pipeline of translators

The game's graphics layer (GX), its post-processing middleware (YEBIS) and its UI (Scaleform) all
write PS4 GPU command buffers (PM4) through the libGnm that is linked into the eboot. The engine
takes over at `sceGnmSubmitCommandBuffers`.

```
game main + GXWorker:1-5  ->  ~70 command buffers a frame  ->  GXRenderThread submits them in order
        |
        v  (each buffer is copied)
bb:DrawScan        replays every register write in order, records each buffer's start state      (serial)
bb:DrawPrep x7     speculative: pipeline key + resource descriptors for each draw                 (parallel, idle priority)
        |
Stage A  shadPS4:GpuCommandProcessor   decodes PM4 again, keeps the register file, verifies the    (serial)
         prepared draw by checksum, snapshots small read-only data into a ring,
         writes one packet per draw into a 16 MiB ring (DrawPipe)
        |
Stage B  bb:DrawRec   applies the packet to its own copy of the registers, binds buffers and       (serial)
         textures through the caches, begins render passes, tracks barriers, runs the copy-shader
         and upscaler logic, records closures into chunks        (+ bb:DrawAhead prefetching for it)
        |
bb:VkRecorder x3   run the closures into Vulkan command buffers, one segment each, and submit      (parallel by segment)
        |
bb:GpuSignals      waits on the timeline semaphore, writes the game's 380-630 fence labels a frame, retires frames
        |
shadPS4:PresentThread (flip cadence, emulated vblank)  ->  bb:Present (acquire, blit, present)
```

Sources: `vk_draw_prep.h:1-14`, `vk_draw_pipe.h:1-10`, `liverpool.cpp:213-493`,
`vk_rasterizer.cpp:1984-2054` and `:2190-2260`, `bbport_roles.cpp:45-50`, `docs/engine-map.md` 1.2-1.3,
`docs/plan.md:1093` (fences).

So one draw is decoded up to four times (scanner, a preparation worker, stage A, stage B's register
copy) and recorded three times (packet, closure, Vulkan command).

- **"Native calls"** replace three libGnm draw functions with stubs, but each stub writes a NOP
  packet carrying the draw into the same PM4 stream, which stage A then decodes
  (`gpu/shim/bbport_native_calls.h:1-22`). The archived plan says it plainly: "their cost on stage
  B barely changed (~3 µs): parsing packets was cheap" (`docs/archive/EMULATION_REMOVAL_PLAN.md`).
- **Frames in flight.** The game allows one. Its third submission of a frame waits until the GPU
  has finished the previous frame (`gnmdriver.cpp:119-139`, `:191-207`). More overlap leaked the
  game's heap. The leak guard for the overlap that is allowed does not run on Windows
  (`gnmdriver.cpp:145-165`: "Said once, not acted on yet").
- **Memory model (0.4.6).** The caches follow the game's create, destroy, map and unmap calls
  (`gpu/shim/engine/gx_resources.h:1-37`); the 288 MiB GX region is imported once and read in place
  with no tracking (`gpu/shim/bbport_guest_memory_win.cpp:2-7`). Images and buffers are still
  *found by address* at each draw, because the draws arrive as PS4 descriptors. Page protection
  remains for the engine's data rings, YEBIS's shared vertex buffer and uploaded copies: 236 guest
  write faults in 3.7 minutes of the release log (`0efb31b7`, "Write fault sites" lines).
- **Shaders.** GCN to SPIR-V by shadPS4's recompiler, at the first draw or queued one frame
  ahead; resource tables read at every draw by x86 code generated per shader, recovered by an
  exception handler when it faults (log: "Native shaders: resource tables read by the walkers";
  `docs/native_shader_compiler.md` "Why"). All stages of a pipeline share one push descriptor set,
  the vertex stage's slots placed after the pixel stage's, so a vertex module is compiled for its
  partner (`docs/memory-model.md`, "First sight", item 2).
- **Pipelines.** Keyed by shaders, vertex formats, target formats, blend state per target, write
  masks, topology, polygon mode, depth clamp and more (`vk_graphics_pipeline.h:33-60`). A disk
  cache, a shipped catalog (1,340 shader states of 682 programs, 1,536 keys:
  `shader-catalog/CUSA03173`) built at the start in 1.5 s on your PC, compile threads plus idle
  burst threads. A pipeline not ready: scene geometry is left out for up to a second, everything
  else waits for it (`vk_rasterizer.cpp:3059-3090`, `:3510-3526`).
- **Semantics by inference.** The frame start is "the pass that copies to a display buffer";
  bone palettes are "stride-16 buffers of certain sizes"; lamp shadow faces, the copy shader, the
  UI phase and the post-processing combine are recognised by shader hash and pattern
  (`vk_rasterizer.cpp:2215-2240`, `:2300-2325`, `:2062-2098`).
- **Upscaling.** AMD FSR through AMD's SDK, DLSS through NGX, TAA. At a 1080p output it runs on
  the HDR scene before the game's post-processing; at any other output on the game's finished,
  tone-mapped frame (`docs/upscaler.md` "Where"; `docs/plan.md` Decisions).

### 2.4 Pacing and presentation

- The **game** paces itself: its pacer (image offset `0x2034770`) loops on `gettimeofday` and
  `usleep` until its target frame time has passed since the last frame's start (disassembled from
  the 1.09 executable: calls at `0x2034977`, `0x2034bd2`, `0x2034be5`). The engine patches the
  target (1/60 ... 1/480) and reads the measured step right after it (`frame_rate.cpp:22-29`).
- The **engine** runs a second clock: a present thread that ticks an emulated vblank at the
  preset's rate (480 Hz when uncapped) and lets flips through at the frame limit
  (`driver.cpp:1224-1432`). `Flip()` queues the real present on another thread and tells the game
  the flip happened at once (`driver.cpp:591-596`, `:1123-1146`).
- The **display** is a third clock nobody reads by default (`BB_VBLANK_PACING` is off:
  `precise_pacing.h:14-16`). The swapchain is plain: borderless, Mailbox asked for, FIFO when the
  driver has none (AMD: `55cc7b16` line 29), minimum images + 1, no present-wait, no present
  timing, no latency markers (grep: none of `present_wait`, `present_timing`,
  `swapchain_maintenance`, latency sleep in `gpu/`).
- Presets are 30, 60, 90, 120, 144, 240 and uncapped (`start/main.cpp:65-99`). No "match my
  display", no arbitrary cap.
- Each frame takes two full-screen passes after the game's last one: a post pass into a frame
  image, then a blit into the swapchain image (`vk_presenter.cpp:752-781`, `:1014-1017`).

### 2.5 Everything else

- **Audio.** FMOD's 256-frame buffers pushed into SDL audio streams, paced by a timer and a
  queue-level controller that keeps at least two buffers queued; WASAPI shared, 10 ms writes
  (`runtime_audio.c:291-327`; log "audio output wasapi: 48000 Hz, 6 channels, 480 frames").
- **Input.** SDL events are pumped on the window thread at most 2 ms apart; the game's pad read
  takes SDL's cached state (`gpu/shim/bbgpu.cpp:438-455`, `runtime_pad.c`).
- **Files.** Read in place from the dump; mods overlaid by path. Loads take 1.8 to 3.8 s with the
  disk at 1% of the time (`0efb31b7` lines 217-432): the rest is the game's own work (its
  decompression thread and per-frame loading steps: `gpu/shim/engine/loading.cpp:42-49`).
- **Saves.** The PS4's save mounts are mapped to plain folders; the game writes its files there
  directly (`runtime_savedata.c:145-218`). The launcher keeps periodic backups.
- **Online.** The Hunter's Dream's protocol ported from bbhost (`gpu/bbnet/thd`, 4,900 lines).
- **Diagnostics.** Very rich: frame statistics, a timeline, thread samplers, hitch and freeze
  reports, GPU breadcrumbs, a GPU profiler, crash dumps. Much of it is compiled into the hot
  paths (27 `fetch_add` sites in `vk_rasterizer.cpp`, 39 in `buffer_cache.cpp`).
- **Build.** `-O2`, thin LTO, optional PGO from a profile that is not in the repository, no
  `-march` (`gpu/CMakeLists.txt:14-26`, `.gitignore`).
- **Tests.** 78 test files, each for one part; no continuous integration in the repository; no test
  that replays a captured frame and compares the picture.

---

## 3. What is already as good as it can be

Said plainly, so the rest is read in proportion.

| Area | Why nothing better is on offer |
|---|---|
| Running the game's code | Native x86-64, direct calls in the game's own ABI, TLS in one load. A recompiler or a call thunk could only add cost. |
| The runtime's semaphores, locks, sleeps | Per-object state, parking on the waiter's own word, one wake per hand-off, adaptive spin. Beta 18's own run: the game's spin gone, +5 to 12% (`docs/plan.md`, "Beta 18's first run"). |
| The GX region in place | Zero copies and zero tracking for the game's per-frame vertex, index and constant data. This is what a native driver does. |
| GPU hand-over | The queue experiment was built, measured equal or worse, and removed (`6d14e36`). The GPU has nothing to do 2.5% of the time. |
| Loading | 1.8 to 3.8 s per area; reading is 1% of it. Only the game's own loading work is left (section 7, "Later"). |
| Method | The register, one switch per change, A/B on the same build, "measure before design". The pipeline-parts measurement and the removed queue are examples of decisions I checked and agree with on the data they had. |
| The game's own limit | At the lamp spot the game's main thread runs about 3.9 ms a frame by itself (`docs/plan.md`, 132's runs). Past roughly 240 to 250 FPS there, only the game's code is left. Game logic above 30 FPS rests on a table of 244 patches; without the source there is no cleaner way. |

---

## 4. The gaps

Severity: **A** a player feels it or data is at risk; **B** costs performance, fidelity or
robustness on common hardware; **C** small or latent; **D** housekeeping. "New" means I did not
find it in `plan.md`'s register.

### 4.1 Smoothness and latency

| # | Gap | Evidence | Sev |
|---|---|---|---|
| S1 | **Shaders compile in play for everyone but the catalog's author.** The catalog is one tester's play: 682 programs of the 13,277 the game creates. A first-seen pipeline costs 51.4 ms median, 84 ms at the 90th percentile on the RX 9070 XT; the non-skippable ones stall the frame. Cold NVIDIA: 100 to 300 ms each. | `shader-catalog/CUSA03173` (counted); `docs/memory-model.md` "The pipeline measurement" (measured); cold runs `27b942f1` (447 pipelines in play, frames 45-180 ms, a 2,557 ms frame) | A |
| S2 | **Three clocks, none of them the display's.** With FIFO (every AMD card today) and a cap equal to the refresh rate, a display fractionally slower than the cap fills every queue between the game and the screen: presenter frames (3) plus swapchain images. Simulated from the code's queue sizes: frame start to scan-out 6 refreshes (100 ms at 60 Hz, 42 ms at 144 Hz) against about 1 when the display is the faster one. With Mailbox the same mismatch drops a frame now and then instead (every 17 s at 60.000 against 59.94). Not seen in the tester's 60 FPS run (its game pauses 14.7 ms a frame by itself: no back-pressure). | `driver.cpp:591-596`, `:1224-1432`; `vk_presenter.cpp:140-151`, `:1107-1120`; `vk_swapchain.cpp:403-436`, `:473`; `fifo_sim.py` in this folder (simulated); `55cc7b16` | A (hardware-dependent) |
| S3 | **No latency or present-time measurement at all.** The frame statistics end at the flip request; what the display does is invisible. S2 cannot be seen in any log. New. | grep, section 2.4 | B |
| S4 | **The minute report makes the worst frame of the minute.** `LogRam` (memory and VRAM budget queries), `LogLoad` (the runtime's lock, semaphore and thread censuses) and a flush of the log run inside `Flip()` on the flip thread; the per-process VRAM listing runs on a thread of its own in the same minute. In three release logs the 5 s window holding those lines has a worst frame of 15.0 to 17.3 ms median (max 30.5) against 7.5 to 10.0 without them. Which of the calls costs the frame I did not isolate (the timeline can). The register records it ("each minute's report makes a 26-30 ms frame") as dropped by the tester on 2026-11-09; moving it off the flip thread is a few lines. | `driver.cpp:613-634`; `gpu/shim/bbport_usage.cpp:429`; `0efb31b7`, `2750da48`, `a292fd3f` (measured here) | B |
| S5 | **Uncapped burns a third of a core on a signal nobody reads.** The present thread times each of 480 emulated vblank ticks a second exactly (a timer, then a spin): "pacing 1 thread 0.31-0.32 cores" uncapped, 0.02 at the 60 cap. The game imports no vblank function (only Open, SetFlipRate, AddFlipEvent, SetBufferAttribute, Close, RegisterBuffers, GetFlipStatus, SubmitFlip). New. | `driver.cpp:1323`, `:1392`, `:1430`; `src/import_names.inc:270-278`, `:576`; `0efb31b7` lines 2167-2475 (measured) | C |
| S6 | **Discrete presets only.** A 165, 100 or 75 Hz display has no matching cap; the register pins "Match display" for later. | `start/main.cpp:65-99` | B |
| S7 | **Audio is pushed on a timer, not pulled by the device.** A free-running 5.33 ms cadence, a controller that holds 2 or more buffers (10.7 ms+) queued, then SDL's stream, then WASAPI shared at 10 ms. End-to-end delay is not measured; my guess is 40 to 55 ms. | `runtime_audio.c:291-327` | C |
| S8 | **Pad state can be up to 2 ms old** when the game reads it (window thread pump). Small against a 16.7 ms frame, a quarter of a 4.3 ms one. | `bbgpu.cpp:438-455` | C |
| S9 | **A game thread can stall on an engine lock inside the fault handler.** One frame had 530.5 ms in write-fault handlers while the upscaler was being created. | `6404cbaf` line 788 | C |

### 4.2 Performance

| # | Gap | Evidence | Sev |
|---|---|---|---|
| P1 | **One serial thread sets the frame rate where draws are many.** Main save, area m35: 161 FPS, stage B 98.6% busy, stage A idle 33%, the game's main thread 0.76 cores, the GPU idle 19 to 27% of its frame. The register has it and puts the frame rate at about 211 FPS if stage B kept up ("stage B cheaper a draw or on two threads", after 0.4.6). | `0efb31b7` lines 2294, 2360, 2167 (measured); `docs/plan.md`, "The tester's main save, a new area (146)" | A on 6-core CPUs, B on the tester's |
| P2 | **The engine uses more CPU than the game.** Same run: chain 2.74 + assist 1.45 + pacing 0.31 = 4.5 cores against the game's 3.41 (62 threads); the process 8.1 cores. At the 60 cap: 0.63 against 1.39. About 11 microseconds of CPU per packet summed over threads (4.2 cores over 380,000 packets a second; 17 per draw at 245,000 draws a second); a native Vulkan renderer spends well under 1 (general knowledge, not measured here). | `0efb31b7` lines 2155, 2167, 2294; `55cc7b16` Roles lines | B |
| P3 | **The game's occlusion culling is off by default.** Every query reads "visible", so the game submits what the PS4 culled (it tests about 180 proxies a frame in a dense view). Turned off for late pop-in at Lantern 0.9.37; not re-measured at 200+ FPS, where a one or two frame lag is 5 to 9 ms against the PS4's own 33. The header still says "default on". The gain is unmeasured: it needs one run with the experimental switch at the m35 spot. New as a performance item. | `vk_occlusion.cpp:109-126`, `vk_occlusion.h:1-2`, `:13-17`; log line "Occlusion: off" | B (to measure) |
| P4 | **Every draw is decoded up to four times and recorded three times** (section 2.3). The preparation workers are speculative, so stage A repeats their work to verify it. | `vk_draw_prep.h:1-14` | B (the cause of P1, P2) |
| P5 | **Descriptor work per draw is most of the limiting thread.** Each draw resolves every buffer and texture by address and pushes a whole descriptor set. In the heaviest view of the 146 run stage B spends 2.2 to 2.6 us a packet, of which bind 0.85, textures 0.47, buffer lookup 0.42, buffers 0.28: about 2.0 us, three quarters of the thread that holds the frame rate. | `docs/plan.md`, "The tester's main save, a new area (146)" (measured) | B |
| P6 | **No `-march`; PGO unrecorded.** The comment keeps the baseline for "the Steam Deck" and says v3 "would shut out CPUs", but `check_cpu` already requires AVX, BMI1, MOVBE and LZCNT and tells the player it needs "Haswell or newer, or an AMD Ryzen", all of which have AVX2, BMI2 and FMA (so does the Deck). Only Jaguar-class and Piledriver-class AMD chips would be lost. The profile PGO uses is not versioned, and the release row names LTO only. Gain: a guess of 2 to 5% on the chain's threads; one A/B run tells. New. | `gpu/CMakeLists.txt:14-26`; `src/probe.c:52-86`; `.gitignore`; `docs/plan.md:1102` | C |
| P7 | **Shared counters on the mutex path.** `locks` and `unlocks` are plain globals on one cache line, incremented by every game thread on every lock and unlock: a data race and line bouncing. Beta 18 removed exactly this for `memcpy` and left it here, and in `runtime_file.c:55-56`. Unmeasured. New. | `src/runtime_mutex.c:115`, `:189-220`; `src/runtime.c:206-208` | C |
| P8 | **Two full-screen passes to present** where one would do (post pass into a frame image, then a blit). About 0.05 ms at 1080p (guess), more at 4K. | `vk_presenter.cpp:752-781`, `:1014-1017` | D |
| P9 | **Render passes begun again 32 to 40 times a frame**, about 6 barriers a frame that wait for all commands, breadcrumbs 1.3 to 2.3% before they were thinned. Known, measured, small. | `docs/plan.md:1100`, `:1108` | C |

### 4.3 Fidelity

| # | Gap | Evidence | Sev |
|---|---|---|---|
| F1 | **Above or below 1080p the upscaler runs after tone mapping.** AMD and NVIDIA both specify linear, pre-post input. At 1440p and 4K (most monitors sold) DLSS and FSR see bloom, depth of field, vignette and the tone curve, and the game's post-processing runs at the reduced size. The 1080p path does it right. Kept by decision ("too much work"). | `docs/plan.md` Decisions, "The upscaler at outputs other than 1080p"; `docs/upscaler.md` "Where" | B |
| F2 | **Auto preset picks Quality (960p inside) at 1440p**, whatever the GPU. | `docs/upscaler.md` "Presets" | C |
| F3 | **HDR is estimated from the 8-bit frame**, not taken from the scene; the scene mode is designed and not built; HDR output is untested (the tester's Windows HDR is off). | `docs/hdr.md`, `docs/hdr-scene-path.md`, `docs/plan.md` "Checks not made" | B |
| F4 | **Object motion, UI, shadows and frame boundaries are guessed from the command stream** (section 2.3). Each guess is a place for a wrong vector or a missed pass after a mod or an unusual scene. | `vk_rasterizer.cpp:2215-2330` | C |
| F5 | **SDR output is 8 bits end to end**; no 10-bit swapchain is asked for outside HDR. | `vk_swapchain.cpp:348-362` | D |

### 4.4 Correctness and robustness

| # | Gap | Evidence | Sev |
|---|---|---|---|
| R1 | **Quitting can cut a save in half.** The window's close button and the engine's own "Quit to Desktop" row in the game's System menu (it posts the same quit event) take one path: save the pipeline cache, drain the GPU, `TerminateNow(0)`. It never asks whether a save is mounted, while the game's threads keep running and the game mounts its save with each autosave, every few seconds (the code's own comment). A watchdog also ends the process after 4 s whatever is in flight. The game writes its files in place; the PS4's mount and unmount made that atomic, the engine's do nothing. The launcher's backups limit the loss, when the launcher started the game. New. | `gpu/shim/bbgpu.cpp:455-507`; `gpu/shim/engine/option_menu.cpp:802-826`; `src/runtime_savedata.c:145-218`, `:186`; `src/runtime_file.c:217-218`, `:718-730`. Not measured: how long a save write takes, so how often the cut would land in one. | A (rare, severe) |
| R2 | **Correctness on recent Intel CPUs depends on a patch list as long as any game thread can fault.** Windows writes the exception frame over the System V red zone; 607 store sites in 153 functions are rewritten, 31 functions are skipped and 42 stores are listed as uncovered. One known case still crashed with the sites protected (effect ribbons, Witch of Hemwick, 14th gen); its fixes are an experimental switch and a patch that removes the ribbon. Today's residual fault sites are not red-zone functions (I disassembled the five in the release log), so this is latent, but it is not in the register. New there. | `tools/redzone_sites.py:1-12`; `patches/redzone.json` (counts); `scripts/patches.py:287-291`; `0efb31b7` fault sites | B (latent) |
| R3 | **Safe mode is a second engine.** After a crash the next run flips 29 switches back: tracked memory, the old semaphores, no native calls, pipelines compiled synchronously, the VRAM manager on. That combination is the least tested configuration in the project and is what a player sees right after a problem, whatever its cause (two of the three crashes in the logs were OptiScaler's). | `start/main.cpp:150-165` | B |
| R4 | **Released on one GPU.** 0.4.6 was validated on the RX 9070 XT; the NVIDIA checks and the 8 GB run were "left for now". The VRAM manager is off by default and the game holds 4.3 GB at 1080p; the most common card in the project's own census is an 8 GB RTX 4060. Engine ids 140 to 146 were built, measured and released within about a day (78 commits on 2026-11-27). | `docs/plan.md` register rows; `55cc7b16` VRAM line; `docs/COMPATIBILITY.md` "Who plays"; `git log` | B |
| R5 | **The frame-overlap leak guard does not run on Windows.** The overlap of two submissions is trusted, not watched; the code only prints once if the heap grows. Known (`gnm-1`). | `gnmdriver.cpp:145-165` | C |
| R6 | **Resource tables are read by generated x86 code with an exception handler as the safety net**; the replacement (the table plan) is built and not the default. | log line "Native shaders"; `docs/native_shader_compiler.md` | C |
| R7 | **An uncaught C++ exception on a compile thread ends the game** (engine 115's crash; that race was fixed in 116, the thread still has no boundary). | `e11c75b9` line 983 | C |
| R8 | **The hitch reporter turns a 26 ms hitch into 250 to 520 ms** when switched on. Opt-in; worth a line in its description. | `054a5566` lines 4599-4757 | D |

### 4.5 Simplicity

| # | Gap | Evidence | Sev |
|---|---|---|---|
| X1 | **323 distinct `BB_` switches** in the engine's sources, 155 of them under `gpu/shadps4`. Rule 4 of the compatibility document ("a switch and the old path") is the cause, and it also says the old path goes once a release has shown the new one. Few have gone. | `design-audit-0.4.6/bb_switches.txt` (counted); `docs/COMPATIBILITY.md` rule 4 | B |
| X2 | **Legacy twins still shipped:** the old semaphores and read/write locks ("this beta only"), the tracked GX path, non-honest labels and their whole branch of `Liverpool::Process`, `BB_COPY_HOLD`/`BB_COPY_MERGE` "due to go". | `src/runtime_sema_legacy.c`, `src/runtime_rwlock_legacy.c`; `liverpool.cpp:371-489` | C |
| X3 | **Stale comments on live behaviour:** occlusion "default on" (it is off); `engine-map.md` is a 0.4.4 snapshot with a status header. | `vk_occlusion.h:2` | D |
| X4 | **Diagnostics in the hot path.** Statistics counters, section scopes and trigger-file polls sit in `Draw` and `DrawRecord`; beta 19 found the statistics' own clock was 10% of stage A. | `vk_rasterizer.cpp:1986-2012`; `docs/plan.md` "A stage A profile" | C |
| X5 | **No picture regression test.** Each renderer change is checked by eye on one PC. A capture-and-replay test on a software Vulkan driver would make the large steps below safe. | `tests/` (listed) | B for what follows |

---

## 5. Where I disagree with the register

1. **"No parts rework" (pipelines from library parts).** The measurement is sound; the question it
   answered was too narrow. It counted how often a new pipeline would find its parts among the
   pipelines *already in the cache* (52 to 58%; in play 10 of 38 had both, 20 one, 8 neither), and
   it assumed the vertex stage needs descriptor slots of its own, written per draw. Two things
   change the answer: (a) if shaders reach textures through one global indexed array and buffers
   through addresses in push constants, no stage has slots at all, so a stage's part depends on
   that stage and on what is bound to it, not on its partner; (b) parts can then be built for the
   shaders the game creates at startup, in the background, not only for cached pairings. A module
   is still specialized on what it meets at the draw: image types and integer formats, buffer
   strides, vertex attribute classes (`shader_recompiler/specialization.h:16-58`), and for pixel
   shaders the input mapping and each target's format and swizzle
   (`shader_recompiler/runtime_info.h:193-250`). So the honest form of the claim is: the *pairing*
   and the *render state* stop costing anything (link 0.0 ms, measured); a *variant* of one stage
   nobody has seen still costs that stage's part (23.5 or 32.6 ms on the RX 9070 XT, about half of
   today's 51.4), unless the translator is also taught to leave target swizzle and conversion to a
   per-draw constant and to place interstage values by semantic (Gnmx's shader structures carry the
   semantic tables it pairs stages by; I did not verify them in this executable). The same change removes most of stage B's
   binding work (P5). The document names the option ("its buffers read by address instead of
   slots") and does not cost it. The shader lab can cost it without touching the game.
2. **"Nothing during play can know a pairing before its draw."** True for the calls that were
   hooked. With pairing-independent parts the pairing no longer needs to be known early, which is
   the better answer than finding it.
3. **"Stage B on two threads" as the CPU plan.** It lengthens a pipeline whose length is already a
   cost (each mid-frame sync waits for every stage). The measured facts point the other way: the
   game hands over about 70 command buffers a frame, the scanner already derives each one's start
   state (0 rebases in all 3,443 statistics lines of the uploaded logs), and 84% of draws arrive
   correctly prepared (`0efb31b7`, the "Draw preparation" lines summed). Translate buffers in
   parallel instead (section 6.3).
4. **The minute report's hitch "dropped".** It is the largest regular frame-time spike in the
   release logs and costs a few lines (S4).
5. **Occlusion as a closed question.** It was switched off on a report from Lantern 0.9.37; the lag
   that caused the pop-in is counted in frames, and a frame is much shorter now (P3). One run tells.
6. **Missing rows.** The red-zone residue and the Hemwick ribbon workaround (R2), save safety at
   exit (R1), the vblank thread's cost (S5), the mutex counters (P7), `-march` and the unversioned
   PGO profile (P6), and the absence of any present-time measurement (S3) are not in the register.
7. **"Decide the GX-direct path by profiling how much time replaying the command stream takes."**
   The profile exists: decoding is cheap, binding and ordering are not. So the decision is not
   "PM4 or GX calls" but "serial stateful translation or parallel stateless translation". PM4 can
   stay as the wire format.

---

## 6. The perfect engine

### 6.1 Principles

1. **One clock: the display.** The engine schedules each frame's start from when it will be shown.
2. **Nothing a player can feel is compiled in play.** Shader parts are built ahead for every
   player; a new pairing or render state costs a link, not a compile.
3. **The game's parallelism is kept.** No serial engine stage is busier than the game's own main
   thread. Translation costs about a microsecond of CPU per draw in total.
4. **Game threads never fault and never wait on an engine lock.**
5. **Knowledge, not inference.** Frame boundaries, passes, skeletons and UI come from the game's
   own calls and objects.
6. **One engine.** No legacy twin. Safe mode removes features, not implementations. Diagnostics sit
   beside the hot path.
7. **The player's data is safe by construction.**
8. **One picture pipeline for every output size**, scene-referred until the last pass.

### 6.2 The design, part by part, against what exists

| Part | Perfect | Today | Distance |
|---|---|---|---|
| Running the game's code, TLS, calls, sync | As today | Done | None |
| **Frame scheduler** | One module owns time. It replaces the game's pacer (the hook sites at its entry and exit already exist) and the present thread's two cadences. Fixed refresh with V-Sync: frame start = next vblank minus the predicted frame cost and a margin, from measured vblanks (the D3DKMT vblank watcher is already in `precise_pacing.cpp`). VRR or tearing: start at the cap's interval, cap any value, default just under the refresh rate. At most one finished frame waits for the display (present-wait where the driver has it, the frame's own fence otherwise). It logs input-to-present and present-to-present times. Anti-Lag 2 and Reflex later plug in here. | Game pacer + emulated vblank + flip cadence, no feedback | Medium; self-contained |
| **Shaders** | Each stage translated without its partner: textures and samplers from one global indexed set, buffers by address, interstage locations fixed per semantic, target swizzle and conversion from a per-draw constant, vertex input dynamic (or pulled). The shaders the game creates are translated and their pipeline-library parts built in the background from the first start; a draw links parts (0.0 ms measured) and an optimized pipeline replaces the linked one a moment later. Pipeline keys shrink to shader variants plus target formats; blend, masks, polygon mode and topology are dynamic state where the driver has it. The catalog shrinks to a list of shader variants (which image types a shader meets), no longer of pairings and states. A fallback tier (no pipeline library) keeps today's path. | Pair-specialized modules, one shared push set, keys with blend and topology, catalog from one player | Large; the centre of the redesign |
| **Binding** | A draw's resources are data: indices and addresses in a small per-draw block. The registry maps a game resource to its index when the game creates it. No lookup by address, no descriptor writes, no "was this written by the GPU" question at a draw. | Lookup by address through two caches, memoized; push descriptors every draw | Follows from shaders |
| **Translation** | Scan (serial, register writes only) gives each command buffer its start state. Workers, one per buffer, decode it once and record Vulkan commands directly into that buffer's own command buffer. A thin serial stitcher handles what needs order: pass boundaries across buffers, barriers between passes, fences, submission. Stage A, stage B, the draw pipe, the closure chunks and the lookahead thread disappear. | Scanner + speculative workers + A + B + recorders | Large; needs binding-as-data first |
| **Memory** | The owner rules finished: no page of the game's is ever protected. Then the page manager, the fault handlers on game threads and the red-zone patch list have no job. A VRAM budget by owner (evict images of destroyed or idle resources) replaces the old manager. | Mostly there; rings, YEBIS's vertex buffer and uploaded copies still watched; old manager off | Small to medium |
| **Culling** | The game's occlusion queries answered in time: results written as the GPU passes them (the progress word built for fences in engine id 140 and removed with the queue in 143 is the mechanism), conservative when unknown. | Off | Small to medium, after measuring |
| **Picture** | Scene at render size, upscaled before the game's post-processing at every output, YEBIS and UI at output size, final composite straight into the swapchain image (10-bit or HDR from the scene). | Right at 1080p only; HDR by estimate; two extra passes | Medium to large |
| **Semantics** | Frame start from the game's frame hook (already hooked for the frame-rate step); skinned draws and bone palettes from the game's draw items; UI from Scaleform's renderer entry. | Shader hashes and buffer sizes | Medium, incremental |
| **Audio and input** | The device pulls: its callback (or event) wakes the game's audio output call; input is sampled by the scheduler at frame start. | Timer push; 2 ms pump | Small |
| **Saves** | A mount is a transaction: writes go to a shadow copy, the unmount commits by rename and keeps the last few generations; exit waits for it. | In place; exit does not look | Small |
| **Build and test** | `-march=x86-64-v3` (with a v2 build for the rare older AMD chip), a versioned PGO profile, CI, and a replay test that renders captured frames on a software driver and compares pictures. | LTO; PGO optional and unversioned; no `-march`; 78 unit test files; no CI, no replay test | Small to medium |
| **Switches** | A few dozen: features and diagnostics. Old paths deleted one release after their replacement shipped. | 323 | Ongoing |
| **Middleware backends (YEBIS, Scaleform, GX straight to Vulkan)** | Only if, after the steps above, decoding the command stream still shows in a profile. With parallel, stateless translation I expect it not to. | Not planned | Probably never needed |

### 6.3 Why parallel translation is believable here

- The game already cuts its frame into about 70 command buffers, built on its main thread and five
  workers (`docs/plan.md`, 132's runs). A buffer recorded on one worker cannot know what another
  left in the registers, so each should set what it uses: an inference, to be counted (below).
- The engine's scanner already computes each buffer's start state serially and cheaply; it reported
  0 rebases in all 3,443 statistics lines of the uploaded logs.
- The workers' speculative results are right for 82 to 98% of draws today (84% over the release
  log). The rest fail stage A's check (a register checksum or its user data differ) or were not
  ready in time; I did not break the 16% down, and the counting build should. Data that changes
  later in the stream (constant-engine dumps, WRITE_DATA) is a small, known set of ranges the
  stitcher can order (the pending-write tables exist); cache state only stage B owns goes away
  with binding-as-data.
- What truly needs order is short: which pass is open at a buffer's edge, barriers between passes,
  the copy shader's ranges, fences. The game syncs with the GPU only at its own submission ends.

What I have **not** verified: that no buffer depends on register state it does not set beyond what
the scanner tracks, and how render passes span buffers. A counting build answers both before any
design is fixed (per buffer: inherited registers actually read, passes open at its edges).

---

## 7. The path from here to there

In order of cost and dependency, not of size of gain: steps 0 to 3 are cheap and independent, and
step 4's lab week can run beside them. Effort figures are guesses. Each step is shippable alone and
keeps the project's habit: a switch, an A/B on the same build, the old path deleted one release
later.

**Step 0. The free fixes (days; no design risk).**
- Move the minute report off the flip thread and find which of its queries stalls the frame (S4).
  Gain: the minute's worst frame from 15-30 ms toward the window's usual 7-10 ms (the measured
  difference; if the stall is in the per-process VRAM query itself, drop that query in play).
- Uncapped: no tick spin when nothing consumes ticks (S5). Gain: 0.31 cores (measured).
- Exit waits for the save unmount (bounded), and the watchdog does not fire while one is mounted
  (R1, first half).
- Per-thread or removed counters on the mutex and file paths (P7).
- One A/B of `-march=x86-64-v3`, and the PGO profile recorded with each release (P6).
- Present-time and input-to-present lines in the frame statistics (S3). Cost: a present-id or
  fence timestamp per frame. Without it step 1 cannot be judged.
- One run with occlusion on at the m35 spot and the lamp spot: draws a frame, FPS, any pop-in (P3).
- Fix the stale occlusion comment; add the missing register rows (section 5.6).
- Risk: none beyond a normal beta.

**Step 1. The frame scheduler (1 to 2 weeks).**
- What: section 6.2, first row. The game's pacer is replaced at its two known hook sites; the
  emulated vblank goes; caps become any number, "match display" and a VRR-aware default included.
- Gains: the FIFO pile-up cannot occur (simulated 100 ms to about 17 ms at 60 Hz in the bad case);
  no periodic dropped or doubled frame on fixed-refresh displays; every refresh rate served;
  the register's pinned "frame lock with Match display" delivered as a by-product.
- Costs: the loading-pace and cutscene code that write the pacer's target move into the scheduler.
- Risks: the game reads its measured frame time for its step; the scheduler must feed it the true
  interval (the step hook already does). Cutscenes are timed per rate. Tests exist for the camera
  and the frame-rate table; add one for the scheduler's cadence. Needs runs on a fixed 60 Hz, a
  144 Hz and a VRR display, AMD and NVIDIA.

**Step 2. Saves as transactions; safe mode as a subset (about a week).**
- What: shadow copy at mount, commit by rename at unmount, three generations kept (R1). Safe mode
  reduced to: mods off, upscaler off, experimental options off, validation on (R3).
- Gain: a save cannot be half-written; a crash's next run is the same engine.
- Cost and risk: a few MB copied per autosave (measure the mount frequency first; if it is every
  few seconds, copy on first write only). Low risk; test with a process kill during a save.

**Step 3. Finish the memory model; a budget for small cards (1 to 2 weeks).**
- What: the last watched pages left to calls (YEBIS's shared vertex buffer, uploaded copies, the
  rings); then delete the game-thread fault path. An owner-based VRAM budget; the 3.5 GB test run.
- Gain: no game thread ever faults (S9, R2 gone by construction; the red-zone list becomes
  documentation). 8 GB and 6 GB cards validated before more players arrive (R4).
- Risk: a write no call tells. The texture net already looks for those and found 3 small ones;
  keep it as a debug check for one release.

**Step 4. Pairing-independent shaders and prebuilt parts (4 to 8 weeks).** The largest single gain
for players who are not the tester, and the step with the most unknowns, so it starts in the lab.
- First, in the shader lab only (no game, about a week): translate the catalog's 1,340 states with
  the new resource model and count (a) the variants per shader that remain once the slot start is
  gone (today 415 of 682 programs have one variant, 151 two, the rest up to 16), (b) how many
  remain once target swizzle and conversion and the interstage mapping are no longer compiled in,
  (c) the GPU time of the hot shaders against today's (`bb-shader-gpu-stats` exists for this).
  Stop if (c) is worse by more than about 2%, or if (b) leaves most pixel shaders with variants
  that only a draw can tell.
- Then: the global texture set and address-based buffers in the engine behind a switch; parts built
  in the background from first start (the default variant of every shader, plus every variant the
  catalog knows); link at first sight; the optimized pipeline behind it.
- Gains: a new pairing or a new render state of known shaders costs a link (0.0 ms measured)
  instead of 51 ms median on AMD, 100-300 ms on a cold NVIDIA driver; a new variant of one stage
  costs that stage's part (about half); the 2 s first-load stall on an empty cache becomes
  background work begun behind the splash; the
  catalog stops growing with every state; stage B loses much of the 2.0 us a packet it spends
  binding in the heavy view (P5), which by itself moves the m35 limit toward the register's 211 FPS
  (how much of the 2.0 goes is a guess until it is built).
- Costs: every cache rebuilt once; a background build on first start (guess: 13,277 shaders at
  25-30 ms a part on 8 idle threads is about a minute on the tester's CPU, several on NVIDIA with a
  cold driver); a second path kept for GPUs without the pipeline library; the translator's resource
  lowering rewritten (`resource_patching_pass.cpp`, the SPIR-V context).
- Risks: descriptor-indexing and buffer-address behaviour on the legacy AMD driver and GTX 10
  (check with `bb-gpu-capabilities` and `validate_pipelines.sh` per family first); linked pipelines
  running slower until the optimized one arrives (measure); integer render targets and unusual
  image types still needing a variant at first sight (the lab's count (b) says how many).

**Step 5. Parallel translation (4 to 8 weeks).** Do it after step 4, not before: binding must be
data first.
- First the counting build of section 6.3. Then: workers produce final, not speculative, draw
  records (stage A shrinks to the stitcher); then workers record Vulkan directly (stage B and the
  recorders go). A verify mode compares each buffer's recorded commands with the serial path's,
  as native calls and the draw pipe were brought up.
- Gains: the m35 spot's limit moves from stage B (98.6% busy at 161 FPS) to the GPU and the game's
  main thread: about 211 FPS by the register's own estimate from 4.73 ms of GPU work, and the main
  thread at 0.76 cores agrees (161 / 0.76). Engine CPU
  per draw falls several-fold (guess: from about 11 us a packet to 2-3 us, summed over threads), which is the
  whole frame rate on 6-core and 4-core CPUs. Mid-frame syncs wait for one short stage, not four.
- Costs: the largest refactor of the renderer; the lookahead thread, draw pipe, chunk recorder and
  much of the scheduler are removed.
- Risks: ordering bugs that show as rare flicker. This is why the replay test (X5) should exist
  before this step starts.

**Step 6. The picture (2 to 3 weeks, independent of 4 and 5).**
- Upscale before post-processing at every output (F1); the composite straight into the swapchain;
  HDR from the scene (the existing plan); Auto preset by GPU headroom, not by lines alone.
- Gains: DLSS and FSR used as specified at 1440p and 4K; real HDR highlights; one fewer pass.
- Risks: YEBIS at a size different from the scene's is the "renderer split" the decision avoided.
  It already works at 1080p output with reduced scene proxies, which is the same split; the open
  part is the game's heaps and YEBIS's targets at 4K. Needs HDR hardware to test.

**Step 7. Delete the old engine (continuous, a little with each release).**
- Switches whose replacement shipped a release ago; the legacy locks; non-honest labels; the
  tracked GX path; pattern detectors replaced by hooks as each becomes available (F4).
- Gain: less to break, less to read; safe mode shrinks by itself.

**Later, on the owner's own list:** frame generation, Reflex and Anti-Lag 2 (they attach to the
scheduler of step 1); an inflate replacement for the game's decompressor if load times ever matter
(guess: 0.5 to 1 s of a 3.7 s load).

### What each step buys, at a glance

| Step | Who feels it | Size of gain | Confidence |
|---|---|---|---|
| 0 | Everyone | One hitch a minute gone; 0.3 core; save safety on exit | High (measured or by construction) |
| 1 | V-Sync and fixed-refresh players, odd refresh rates | Up to 5 refreshes of latency; no periodic judder | Medium (simulated; mechanism verified in code) |
| 2 | Anyone whose game is ever killed mid-save | No corrupt save | High |
| 3 | 6-8 GB cards; recent Intel CPUs | No VRAM cliff untested; no latent corruption | Medium |
| 4 | Every player without a full cache, in every new area | 50-300 ms stalls become a link for known shaders, about half for a new variant | Medium: the mechanism is measured, the variant count is not |
| 5 | 4- to 8-core CPUs; dense areas on any CPU | 161 to about 211 FPS at the m35 spot (the register's estimate), part of it already from step 4; engine CPU several-fold lower (guess) | Medium |
| 6 | 1440p, 4K and HDR players | Cleaner upscaling, true HDR | Medium |
| 7 | The project | Fewer paths | High |

---

## 8. What I covered and what I did not

**Read closely (code):** `src/probe.c`, `runtime.c`, `runtime_host.c`, `host_sync.h`,
`runtime_sema.c`, `runtime_mutex.c` (first half), `runtime_thread.c` (first third),
`runtime_audio.c`, `runtime_savedata.c` (mount paths); `gpu/shim/bbgpu.cpp` (init, window thread,
exit), `bbport_park.*`, `bbport_roles.h`, `bbport_native_calls.h`, `precise_pacing.h`,
`engine/option_menu.cpp` (the quit rows),
`engine/frame_rate.cpp` and `loading.cpp` (headers and the pacer hooks), `gx_resources.h`;
`videoout/driver.cpp` (present thread, flip), `video_out.cpp` (flip and vblank calls),
`gnmdriver.cpp` (submission, frame overlap); `liverpool.cpp` (`Process`, wait packets);
`vk_swapchain.cpp`, `vk_presenter.cpp` (prepare, present), `vk_draw_pipe.h` (first third),
`vk_draw_prep.h`, `vk_graphics_pipeline.h`, `vk_rasterizer.cpp` (`Draw`, the start of `DrawRecord`,
skip and late bind), `vk_occlusion.h/.cpp` (design, default), `vk_runtime.cpp` (`FlushBarriers`);
`start/main.cpp` (presets, switch groups), `start/prepare.cpp` (red zone); `gpu/CMakeLists.txt`,
`build.sh`.

**Read for claims and checked where cited:** `docs/plan.md` (the register in condensed form and
the beta 18 to 21 sections in full), `engine-map.md` (sections 0 and 1), `memory-model.md` (goal,
status, "First sight", "The pipeline measurement"), `parallel-stageb.md` (plan B),
`native_shader_compiler.md`, `upscaler.md`, `hdr.md`, `hdr-scene-path.md`, `COMPATIBILITY.md`,
`archive/EMULATION_REMOVAL_PLAN.md`.

**Logs:** all 61 Hunter's Workshop and both Lantern logs summarised by script (`logsum.txt`); read
in detail: `0efb31b7` (146, main save), `55cc7b16` (60 FPS cap), `2750da48`, `a292fd3f`, `054a5566`
(hitch reports), `6404cbaf`, `c4112a1a`, `e11c75b9` (crashes), `27b942f1` (cold cache).

**Measured or modelled here:** the minute-report windows (three logs); residual write faults and
their sites, disassembled against the red-zone list; the catalog's contents; the switch count; the
game's pacer, disassembled, its two imported calls resolved through the executable's relocation
table to `gettimeofday` and `sceKernelUsleep`; the FIFO queue model (`fifo_sim.py`).

**Not covered, or only by outline:**
- The shader recompiler's internals (about 30,000 lines) and the SPIR-V it emits. What a module
  is specialized on I took from `specialization.h` and `runtime_info.h`, which I read, and from the
  documents; I did not read the passes that would have to change. Step 4 begins with a lab
  measurement for that reason.
- The buffer cache and texture cache internals (about 13,000 lines) beyond their headers and the
  paths named above; the barrier tracker; the upscaler, TAA, DLSS and FSR code (about 4,000
  lines); HDR passes; the copy-shader HLE.
- Online (`gpu/bbnet`), the movie player, AJM audio decode, trophies, cheats, the in-game menus,
  input bindings and mouse camera, mods and patch compilation, the Python scripts, the Linux
  packaging and the launcher. I listed and sized them; I did not audit them.
- Nothing was run: no build, no game, no GPU. Every performance number is the project's own or
  comes from the uploaded logs; the latency figures in S2 are a model, and nothing in the logs can
  confirm or refute them.
- Assumptions I could not check and have labelled where used: that each command buffer's state
  dependence is what the scanner tracks (step 5); how much occlusion culling removes (P3); the
  gains of `-march` and of the mutex counters (P6, P7); audio delay (S7); pipeline-library and
  descriptor-indexing support on the legacy AMD driver and GTX 10 (step 4).

Working files, in `design-audit-0.4.6/`: `logsum.py` and `logsum.txt` (per-log summary),
`bb_switches.txt` (the switches), `fifo_sim.py` (the queue model). The running notes were not kept.
