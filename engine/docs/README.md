# Engine documents

What each document here is for. Checked against the code at 0.4.4 (2026-11-03); a document written
for an older version says so at its top. Finished plans, closed investigations and removed
features are in [archive/](archive/README.md) (was `history/`).

## For players and testers

- [release-notes-0.4.6.md](release-notes-0.4.6.md), [0.4.5](release-notes-0.4.5.md), [0.4.4](release-notes-0.4.4.md),
  [0.4.3](release-notes-0.4.3.md), [0.4.2](release-notes-0.4.2.md), [0.4.0](release-notes-0.4.0.md):
  what changed in each release.
- [MODS.md](MODS.md): file mods, where they go and how the engine merges them.
- [COMPATIBILITY.md](COMPATIBILITY.md): graphics cards and drivers, and what the engine does on each.
- [hdr.md](hdr.md): HDR output and its settings.

## The plan, the log and the map

- [plan.md](plan.md): what comes next (0.4.6, the memory model release, then the rest), the ground
  rules, the decisions that stand, what waits on the tester, and the register: every open item with
  where it is scheduled.
- [design-audit-0.4.6.md](design-audit-0.4.6.md): an independent read-only audit of the released
  0.4.6 code (2026-11-28): the engine as it is, 36 gaps, the perfect engine and a seven-step path to
  it; review notes at its top, its working files in [design-audit-0.4.6/](design-audit-0.4.6/). Its
  gaps are rows in plan.md's register.
- [release-page-0.4.6.md](release-page-0.4.6.md): the GitHub release page's text for 0.4.6, its files
  and their checksums.
- [performance.md](performance.md): what the 0.4.4 logs show about smoothness and frame rate: the
  VRAM cleanup's long frames, where the GPU's frame goes, and what each costly item is.
- [changelog.md](changelog.md): every change since Hunter's Workshop began, with its measurements and
  credits, newest at the bottom.
- [community-fixes.md](community-fixes.md): what the other Bloodborne PC projects fixed, vetted against
  Hunter's Workshop, and the reviews of bbport 0.7, Lantern 0.9.38 and 0.9.39, and bbhost.
- [engine-map.md](engine-map.md): how the engine works (threads, a frame from the game's commands to
  the screen, where the GPU and CPU time goes) and the reviewed optimization ideas, with the status of
  each after 0.4.4 beta 21 at its top; the open ones are ordered in plan.md.
- [launcher-text-review.md](launcher-text-review.md): every launcher row's title, line and tooltip, with
  the texts proposed for 0.4.4's text pass (applied).

## How parts of the engine work

- [parallel_gpu.md](parallel_gpu.md): the GPU command processing threads (the two-stage draw
  pipeline, recording threads, copy threads) and how the game's fences are written.
- [parallel-stageb.md](parallel-stageb.md): the draw recording thread and its lookahead thread.
- [pipeline_compiles.md](pipeline_compiles.md): shader and pipeline compiles, the cache and the waits
  behind them.
- [native_shader_compiler.md](native_shader_compiler.md): the shader translator's native paths
  (constant buffers, resource tables).
- [motion_vectors.md](motion_vectors.md): motion vectors for the upscalers (camera and object motion).
- [upscaler.md](upscaler.md): the upscalers (TAA, DLSS, AMD FSR through AMD's FSR SDK), where they run
  and their inputs.
- [hdr-scene-path.md](hdr-scene-path.md): the plan for HDR from the scene (the next HDR mode).
- [online-update.md](online-update.md): 0.4.6 beta 14, The Hunter's Dream's 0.2.31 update (the games'
  greeting, from bbhost): what changed, why HW breaks, and the design.

## Frame rate

- [frame-rate-survey.md](frame-rate-survey.md): Kyo's 60 FPS++ entry by entry, and what the engine's
  frame-rate corrections do with each.
- [high-fps-audit.md](high-fps-audit.md): what in the game still assumed 30 FPS, and what was done.

## GPU memory

- [memory-model.md](memory-model.md): 0.4.6's memory model (the engine following the game's own
  calls, not its memory): the design, the research of 2026-11-08 (YEBIS in 1.09, bbhost, bbport,
  Lantern) and the roadmap beta by beta, with what each must show before the next.
- [gpu-memory.md](gpu-memory.md): why frames were late while memory was moved, and what 0.4.4 did
  about it (the GX region read in place, fences written when the GPU is done).
