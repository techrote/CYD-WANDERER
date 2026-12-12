import csv,itertools,json,statistics as st
from pathlib import Path
rows=list(csv.reader(open('row-steps.csv')))
full=[]
while rows:
 values=[]
 while len(values)<240:
  values+=list(map(int,rows.pop(0)))
 assert len(values)==240
 full.append(values)
assert len(full)==336
def stats(v):
 v=sorted(v)
 return {'sum':sum(v),'p50':st.median(v),'p95':v[int(.95*len(v))],'max':max(v)}
jobs=[(i, f[j:j+8]) for i,f in enumerate(full) for j in range(0,240,8)]
masks=[(0,)+x for x in itertools.combinations(range(1,8),3)]
views=lambda i:i//48
train=[f for i,f in jobs if views(i) not in (2,5)]
test=[f for i,f in jobs if views(i) in (2,5)]
def cost(f,mask):
 a=sum(f[i] for i in mask)
 return max(a,sum(f)-a)
def blocks(f):return max(sum(f[:2]),sum(f[2:4]))+max(sum(f[4:6]),sum(f[6:]))
def compare(data,m):
 return stats([cost(f,m) for f in data])
winner=min(masks,key=lambda p:sum(cost(f,p) for f in train))
ret=dict(views_held_out=[2,5],training_best_mask=winner,frames=len(full),jobs=len(jobs),test_jobs=len(test))
for key,part in [('train',train),('test',test)]:
 d=dict(current_8=compare(part,(0,2,4,6)),contiguous_8=compare(part,(0,1,2,3)),train_winner_8=compare(part,winner),
 current_4=stats([blocks(f) for f in part]),oracle_8=stats([min(cost(f,p) for p in masks) for f in part]))
 ret[key]=d
print(json.dumps(ret,indent=2))
