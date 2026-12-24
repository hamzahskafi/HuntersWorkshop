# Hunter's Workshop 0.4.7

What changed since 0.4.6, for the release page. The engine work behind each line is in
`docs/changelog.md`, the findings in [design-audit-0.4.6.md](design-audit-0.4.6.md) (the ids S3, S4,
S5 and P7 are its), and what comes next in `docs/plan.md`.

## Beta 1 (engine id 147): the design audit's small fixes

- **No hitch once a minute.** Once a minute the engine writes a report to the log: memory, VRAM,
  frame rate and the game's thread and lock counts. The thread that hands finished frames to the
  screen used to write it, so that frame came late: in the 0.4.6 logs the 5 seconds holding the
  report had a worst frame of 15 to 17 ms, against 7.5 to 10 ms without it. The report now runs on a
  thread of its own (`bb:Report`). (S4)
- **Less CPU with no FPS limit.** With no limit at all (FPS limit 0), the engine kept a 480 Hz
  vblank clock and timed every one of its ticks exactly by spinning on a core, about a third of a
  core in all. Nothing reads those ticks unless the game flips on them, and the game imports no
  vblank function. The ticks now spin only when the game's flip rate puts its flips on them. The log
  now says which case applies ("VideoOut: the game's flip rate ..."), once at the game's first call
  and again if it changes. With the uncapped preset's 240 FPS limit, or any other limit, nothing
  changes: the ticks never spun there. (S5)
- **The game's locks no longer share counters.** Every lock, unlock, wait and wakeup of the game's
  locks added one to a count shared by all its threads, a data race on one cache line, kept only for
  one line at exit. Those counts are gone; the exit line keeps how many locks and condition
  variables the game made. (P7)
- **How long a frame takes to reach the screen** (with the frame statistics on): a new `Present:`
  line every 5 seconds. It gives the median and worst time from the game's flip to the end of the
  engine's present call, split into its steps:
  - the GPU command thread working through the frame to its flip;
  - the frame being prepared;
  - the hold for the FPS limit or the vblank;
  - the wait for the swap thread;
  - the present call itself.

  It also gives the time from the newest controller read before the flip to the end of that
  present: at least that long passes between pressing a button and the engine handing the frame to
  the screen. It can be longer, because the game may have read the controller for that frame
  earlier. When the display then shows the frame isn't known to the engine; with V-Sync on, it's
  the next refresh at the earliest. (S3)

No change to the picture, the settings or the shader cache: the GPU cache keeps its id
(`0b85032af81d0468`), so no one rebuilds their shaders.

### What to check

- With the frame statistics on: the 5 seconds holding the minute's `Memory:` line should no longer
  have a worse worst frame than the windows around it.
- With FPS limit 0: the `Roles:` line's pacing thread should be near 0.02 cores rather than 0.31,
  unless the log says "the game's flip rate 1 (flips on vblank ticks)".
- The new `Present:` line.
