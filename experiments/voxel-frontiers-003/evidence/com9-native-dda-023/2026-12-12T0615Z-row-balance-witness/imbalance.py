import csv,statistics as st
F={}
for f,y,w,h in csv.reader(open('rows.csv')):
 f,y,w,h=map(int,(f,y,w,h));F.setdefault(f,[]).append((y,w,h))
assert len(F)==336 and all(len(v)==240 for v in F.values())
def pct(x,q):
 v=sorted(x);return v[min(len(v)-1,int(len(v)*q))]
print('shape_weight,rows,policy,over_ideal_med,over_ideal_p95,work_speedup_med_pct,work_speedup_p95_pct')
for shape in (0,4,16):
 for rows in (4,8,16):
  budgets={k:[] for k in ('contiguous','interleaved','dynamic')}
  ratios={k:[] for k in budgets}
  for f,V in F.items():
   W=[w+h*shape+320 for _,w,h in sorted(V)]
   cost={k:0 for k in budgets}
   for i in range(0,240,rows):
    x=W[i:i+rows];a,b=x[:rows//2],x[rows//2:]
    cost['contiguous']+=max(sum(a),sum(b))
    cost['interleaved']+=max(sum(x[::2]),sum(x[1::2]))
    ds=[0,0]
    for z in x:ds[ds[0]>ds[1]]+=z
    cost['dynamic']+=max(ds)
   for k,n in cost.items():
    budgets[k].append(2*n/sum(W)-1)
    ratios[k].append(100*(cost['contiguous']/n-1))
  for k in budgets:
   print(shape,rows,k,*(f'{n:.5f}' for n in (st.median(budgets[k]),pct(budgets[k],.95),st.median(ratios[k]),pct(ratios[k],.95))),sep=',')
