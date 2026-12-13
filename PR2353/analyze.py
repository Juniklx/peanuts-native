"""Run with Python 3.9+ from any directory. No external dependencies."""
from pathlib import Path
import csv, statistics as st
root = Path(__file__).resolve().parent
def analyze(run, real_only=False):
    q, shown = [], []
    with (root/(run+'.csv')).open() as f:
        for row in csv.DictReader(f):
            item = int(row['line']), int(row['id']), int(row['relative_ns'])
            (q if row['kind']=='queue' else shown).append(item)
    assert all(x[2]<y[2] for x,y in zip(shown,shown[1:]))
    visible = {j:i for i,(_,j,t) in enumerate(shown) if j}
    indices = [i for i,(_,j,_) in enumerate(q) if j or not real_only]
    gaps = {i:q[i][2]-q[h][2] for h,i in zip(indices,indices[1:]) if q[i][2]-q[h][2]>100_000_000}
    for i,gap in gaps.items():
        line,j,t = q[i]
        reason=''
        if t<60_000_000_000: reason='first_60s'
        elif q[-1][2]-t<1_500_000_000: reason='end'
        elif not j: reason='generated_anchor'
        elif any(abs(q[k][2]-t)<1_500_000_000 for k in gaps if k!=i): reason='cluster'
        elif all(x for _,x,_ in q[i-3:i]): reason='no_recent_generation'
        row=[run,line,j,t/1e6,gap/1e6]
        if reason:
            yield row+[reason,'','','','','']
            continue
        z=next(k for k in range(i+1,len(q)) if q[k][1]==0)
        l=visible[j]
        p=next(k for k in range(l+1,len(shown)) if shown[k][1]==0)
        yield row+['kept',q[z][0],(q[z][2]-t)/1e6,shown[l][0],shown[p][0],(shown[p][2]-shown[l][2])/1e6]
runs=['A1','A2','B1','B2']
for mode in (False,True):
    rows=[r for run in runs for r in analyze(run,mode)]
    if not mode:
        with (root/'events.csv').open('w',newline='') as f:
            w=csv.writer(f)
            w.writerow('run queue_line real_or_generated_id elapsed_ms gap_ms selection generated_line queue_delay_ms real_shown_line generated_shown_line shown_delay_ms'.split())
            w.writerows(rows)
    print('Real-only gap detection' if mode else 'All queue entries')
    for group in runs+['A','B']:
        items=[r for r in rows if r[0].startswith(group) and r[5]=='kept']
        print(group,len(items),'queue median/max and shown median/max (ms)')
        for col in (7,10):
            data=[r[col] for r in items]
            print(round(st.median(data),2),round(max(data),2))
