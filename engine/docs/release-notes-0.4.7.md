# Hunter's Workshop 0.4.7

What changed since 0.4.6, for the release page. The engine work behind each line is in
`docs/changelog.md`, the findings in [design-audit-0.4.6.md](design-audit-0.4.6.md) (the ids S3, S4,
S5 and P7 are its), and what comes next in `docs/plan.md`.

## The design audit's small fixes

- **No hitch once a minute.** Once a minute the engine writes a report to the log: memory, VRAM,
  frame rate and the game's thread and lock counts. The thread that hands finished frames to the
  screen used to write it, so that frame came late: in the 0.4.6 logs the 5 seconds holding the
  report had a worst frame of 15 to 17 ms, against 7.5 to 10 ms without it. The report now runs on a
  thread of its own (`bb:Report`). With the frame statistics on, a `Report:` line says how long the
  report took and which part of it. (S4)
- **The thread that paces frames no longer burns a third of a core** (uncapped presets). That
  thread sleeps until a frame arrives or the next of its 480 timing ticks a second is due. On
  Windows that sleep counted whole milliseconds, so through the last fraction of a millisecond
  before every tick it asked "is it time yet?" in a tight loop: 0.32 of a core at 235 FPS in the
  0.4.6 logs, for nothing. The sleep is now exact and wakes the moment a frame arrives. With no FPS
  limit at all (FPS limit 0) the engine also spun deliberately before each tick, about 0.05 of a
  core; that spin now runs only when the game flips on the ticks, which it doesn't. (S5)
- **The game's locks no longer share counters.** Every lock, unlock, wait and wakeup of the game's
  locks added one to a count shared by all its threads, a data race on one cache line, kept only for
  one line at exit. Those counts are gone; the exit line keeps how many locks and condition
  variables the game made. (P7)
- **How long a frame takes to leave the engine** (with the frame statistics on): a new `Present:`
  line every 5 seconds. It gives the median and worst time from the game's flip to the end of the
  engine's present call, split into its steps:
  - the GPU command thread working through the frame to its flip;
  - the frame being prepared;
  - the hold for the FPS limit or the vblank;
  - the wait for the swap thread;
  - the present call itself.

  It also gives the time from the newest controller read before the flip to the end of that
  present. That's a lower bound on the delay between a button and the picture: the game may have
  read the controller for that frame earlier, and the engine doesn't know when the display shows
  the frame after the present call (with V-Sync on, the next refresh at the earliest). (S3, in
  part: the display's side is still unmeasured.)

No change to the picture, the settings or the shader cache: the GPU cache keeps its id
(`0b85032af81d0468`), so no one rebuilds their shaders.

## The betas

**Beta 2 (engine id 148).** A second pass over beta 1 found its CPU fix half done. Beta 1 removed
the deliberate spin before each tick (about 0.05 of a core) and left the larger cost, the
whole-millisecond sleep's tight loop (about 0.25). Beta 2 replaces that sleep
(`PrecisePacing::Signal`, with a test of its own). It applies with an FPS limit too: the uncapped
preset's 240 FPS limit had the same loop. Also in beta 2: the `Report:` line, and the per-frame
allocation beta 1 added to every present is gone.

**Beta 1 (engine id 147).** The four fixes as first built. Its `Present:` line and its report
thread are as described above.

### What to check (frame statistics on)

- **The `Roles:` line's pacing thread.** At your usual uncapped settings it was 0.32 cores. It
  should now be a few hundredths. This is the number that says whether the CPU fix worked.
- **The window holding the minute's `Memory:` line.** Its worst frame should no longer stand out
  from the windows around it. The `Report:` line after it says what the report cost.
- **The `Present:` line.**
- **Frame pacing.** The thread that paces frames changed how it sleeps, so anything new in how
  frames feel (stutter, uneven motion) at your usual settings is worth a note, and one run at the
  60 preset too.
