import csv, json, math, statistics, sys
from collections import defaultdict
windows=defaultdict(list)
for x in csv.DictReader(open(sys.argv[1])):
    frame,view,g,d,row,steps,shape=map(int,x.values())
    assert row==len(windows[frame])
    windows[frame].append((steps,shape,view,d,g))
assert len(windows)==336 and all(len(w)==240 for w in windows.values())
def get(a, w, k):
    return [320*2+s+k*t for s,t,_,_,_ in a]
def split(z,inter):
    order=z[::2]+z[1::2] if inter else z
    n=len(z)//2
    return max(sum(order[:n]),sum(order[n:]))
def quant(v,q):
    return sorted(v)[math.ceil(len(v)*q)-1]
cases=[(2,False),(4,False),(4,True),(8,False),(8,True)]
summ={}
neg=[320*2+x for x in [100,101,200,201,300,301,400,401]]
assert split(neg,False)!=split(neg,True)
for w in [0,8,24]:
    results={}
    for size,parity in cases:
        vals=[]; service=[]; exactH=[]
        for frm,a in windows.items():
            wts=get(a,size,w)
            final=[split(wts[i:i+size],parity) for i in range(0,240,size)]
            base=[split(wts[i:i+4],False) for i in range(0,240,4)]
            vals.append(sum(final)/sum(base)); service.append(max(final)/max(base))
            if a[0][2:]==(6,64,3) and (frm-1)%3==0:exactH.append([sum(final),max(final)])
        results[f'{size}-{"parity" if parity else "contiguous"}']={
           'dispatches_and_service_points_per_frame':240//size,'median_work_ratio':statistics.median(vals),
           'p95_work_ratio':quant(vals,.95),'p95_longest_job_ratio':quant(service,.95),'H_stationary_units':exactH[0]}
    summ[w]=results
print(json.dumps(dict(frames=336,row_samples=80640,baseline='4-contiguous',shape_step_sensitivity=summ),indent=2))
