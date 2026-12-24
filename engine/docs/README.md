# Engine documents

What each document here is for. Cleaned up on 2026-12-04, after 0.4.6: what no longer describes the
engine or the plan moved to the archive; a document written for an older version says so at its top. Finished plans, closed investigations and removed
features are in [archive/](archive/README.md) (was `history/`).

## For players and testers

- [release-notes-0.4.7.md](release-notes-0.4.7.md) (betas), [0.4.6](release-notes-0.4.6.md), [0.4.5](release-notes-0.4.5.md), [0.4.4](release-notes-0.4.4.md),
  [0.4.3](release-notes-0.4.3.md), [0.4.2](release-notes-0.4.2.md), [0.4.0](release-notes-0.4.0.md):
  what changed in each release.
- [MODS.md](MODS.md): file mods, where they go and how the engine merges them.
- [COMPATIBILITY.md](COMPATIBILITY.md): graphics cards and drivers, and what the engine does on each.
- [hdr.md](hdr.md): HDR output and its settings.

## The plan, the log and the map

- [plan.md](plan.md): where things stand and what comes next ("Now: after 0.4.6": read it first),
  the ground rules, the decisions that stand, and the register: every open item with where it is
  scheduled.
- [design-audit-0.4.6.md](design-audit-0.4.6.md): an independent read-only audit of the released
  0.4.6 code (2026-11-28): the engine as it is, 36 gaps, the perfect engine and a seven-step path to
  it; review notes at its top, its working files in [design-audit-0.4.6/](design-audit-0.4.6/). Its
  gaps are rows in plan.md's register.
- [release-page-0.4.6.md](release-page-0.4.6.md): the GitHub release page's text for 0.4.6, its files
  and their checksums.
- [changelog.md](changelog.md): every change since Hunter's Workshop began, with its measurements and
  credits, newest at the bottom.
- [community-fixes.md](community-fixes.md): what the other Bloodborne PC projects fixed, vetted against
  Hunter's Workshop, and the reviews of bbport 0.7, Lantern 0.9.38 and 0.9.39, and bbhost.

## How parts of the engine work

- **How the engine works as a whole:** [design-audit-0.4.6.md](design-audit-0.4.6.md), section 2 (the
  engine as it is at 0.4.6). The older map, [archive/engine-map.md](archive/engine-map.md), describes 0.4.4 and keeps the
  ids of the optimization ideas the register still uses (`renderer-7`, `mem-4`, ...).
- [handoffs-and-placement.md](handoffs-and-placement.md): 0.4.6 beta 18: the threads' roles and
  priorities, and the game's semaphores and locks rebuilt on a parking word.
- [stage-a-cost.md](stage-a-cost.md): 0.4.6 beta 19: the GPU command thread's cost a draw, and what
  was taken off it.
- [chain-waits.md](chain-waits.md): 0.4.6 beta 20: the render chain no longer waiting on slower
  threads (the role-aware lock, the lock-free submission queue).
- [gpu-fences.md](gpu-fences.md): 0.4.6 beta 21: how the game's fences reach the GPU, the queue
  that was tried and taken out, and the cuts at pass ends.
- [parallel-stageb.md](parallel-stageb.md): the draw recording thread and its lookahead thread. Its plan
  for stage B on two threads is challenged by the design audit (section 5.3), undecided.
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

## GPU memory

- [memory-model.md](memory-model.md): 0.4.6's memory model (the engine following the game's own
  calls, not its memory): the design, the research of 2026-11-08 (YEBIS in 1.09, bbhost, bbport,
  Lantern) and the roadmap beta by beta, with what each must show before the next.
