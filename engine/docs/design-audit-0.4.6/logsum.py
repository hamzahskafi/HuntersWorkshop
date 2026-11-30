import re,sys,glob,os,statistics
rows=[]
for f in sorted(glob.glob(sys.argv[1]+'/*.log'), key=lambda p: p.split('-',1)[1]):
    name=os.path.basename(f).split('-',1)[1]
    eng='';limit='';fp=[];fps=[];stalls=0;stall_ms=[];lines=0;crash=0;hitch=0;gpu='';pm=''
    with open(f,errors='replace') as fh:
        for i,l in enumerate(fh):
            lines+=1
            if i==0:
                m=re.search(r'engine (\S+),',l); eng=m.group(1) if m else l[:40].strip()
            if 'VideoOut: vblank' in l:
                m=re.search(r'frame limit (\d+)',l); limit=m.group(1)
            if l.startswith('Frame pacing:'):
                m=re.search(r'median ([\d.]+) ms, stddev ([\d.]+) ms, p99 ([\d.]+)',l)
                if m: fp.append(tuple(map(float,m.groups())))
            if l.startswith('Frame stats:'):
                m=re.search(r'([\d.]+) FPS, worst frame ([\d.]+)',l)
                if m: fps.append((float(m.group(1)),float(m.group(2))))
            if l.startswith('Stall:'):
                m=re.search(r'Stall: ([\d.]+) ms',l)
                if m: stalls+=1; stall_ms.append(float(m.group(1)))
            if 'Hitch' in l[:12]: hitch+=1
            if 'falling back to Fifo' in l: pm='fifo-fallback'
            if l.startswith('GPU: AMD') or l.startswith('GPU: NVIDIA') or l.startswith('GPU: Intel'):
                gpu=l[5:40].strip()
            if 'exited with code' in l or 'EXCEPTION' in l or 'Crash' in l[:8]: crash+=1
    med=lambda xs: statistics.median(xs) if xs else float('nan')
    rows.append((name[:-4],eng,limit,len(fps),med([x[0] for x in fps]),med([x[0] for x in fp]),med([x[1] for x in fp]),med([x[2] for x in fp]),stalls,max(stall_ms) if stall_ms else 0,hitch,pm,lines))
print('log engine limit nwin medFPS medFT sdFT p99FT stalls maxStall hitch pm lines')
for r in rows: print(' '.join(str(round(x,2)) if isinstance(x,float) else str(x) for x in r))
