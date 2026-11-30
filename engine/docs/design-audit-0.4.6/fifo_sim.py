# Model of the capped preset on a FIFO swapchain, from the code's queue sizes:
#  - game pacer: frame start = max(prev start + Pg, when unblocked); flip request r ms later (render)
#  - PrepareFrame needs a free presenter Frame (pool F = swapchain image count, vk_presenter.cpp:140-151)
#  - swap thread (driver.cpp SwapThread): serial; AcquireNextImage blocks while no image is free
#  - FIFO swapchain with N images: 1 on screen, queued ones latch one per vblank (period Pd)
# Output: steady-state delay from the game's frame start (input sample) to scan-out start.
import heapq, sys
def sim(Pg, Pd, N=3, F=3, render=5.0, T=600000.0):
    t=0.0; vb=0.0  # ms
    queued=[]      # frames queued in swapchain (FIFO), each = frame start time
    displayed=None
    free_images=N-1  # one starts on screen
    free_frames=F
    swap_q=[]      # (ready_time, start_time) waiting for swap thread
    swap_busy_until=0.0
    lat=[]
    next_start=0.0
    events=[]  # we step in small dt for simplicity
    dt=0.02
    pending_prepare=None  # (start_time, ready_time) waiting for a free Frame
    in_swap=None   # frame the swap thread holds, waiting to acquire
    game_blocked=False
    while t<T:
        # vblank
        if t>=vb:
            if queued:
                displayed=queued.pop(0)
                free_images+=1  # the old displayed image returns
                if t>T/2: lat.append(vb-displayed)
            vb+=Pd
        # game starts a frame if not blocked (one pending prepare blocks stage B -> the game soon after)
        if pending_prepare is None and t>=next_start:
            pending_prepare=(next_start if next_start>t-dt else t, (next_start if next_start>t-dt else t)+render); next_start=(next_start if next_start>t-dt else t)+Pg
        # stage B PrepareFrame: needs render done and a free Frame
        if pending_prepare and t>=pending_prepare[1] and free_frames>0:
            free_frames-=1; swap_q.append(pending_prepare[0]); pending_prepare=None
            if next_start<t: next_start=t  # the game was held: it starts the next frame now
        # swap thread
        if in_swap is None and swap_q:
            in_swap=swap_q.pop(0)
        if in_swap is not None and free_images>0:
            free_images-=1; queued.append(in_swap); in_swap=None; free_frames+=1
        t+=dt
    lat.sort()
    return lat[len(lat)//2], lat[-1], len(lat)
for Pg,Pd,label in [(1000/60.0,1000/60.02,'game 60.000, display 60.02 Hz'),
                    (1000/60.0,1000/59.94,'game 60.000, display 59.94 Hz'),
                    (1000/144.0,1000/143.86,'game 144.000, display 143.86 Hz'),
                    (1000/144.0,1000/144.05,'game 144.000, display 144.05 Hz'),
                    (1000/120.0,1000/119.88,'game 120.000, display 119.88 Hz')]:
    med,mx,n=sim(Pg,Pd)
    print(f'{label}: frame start -> scan-out median {med:.1f} ms, max {mx:.1f} ms ({med/Pd:.1f} refreshes)')
