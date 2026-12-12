import zipfile, tarfile, hashlib, json, struct, csv,io
def H(data):return hashlib.sha256(data).hexdigest()
def image(data):
 assert data[0]==0xE9 and 1<=data[1]<=16
 mode=data[2];chip=struct.unpack_from('<H',data,12)[0];assert chip==0
 pos=24; chk=0xef; parts=[]
 for i in range(data[1]):
  addr,n=struct.unpack_from('<II',data,pos);pos+=8
  assert pos+n<=len(data);parts.append([hex(addr),n])
  for q in data[pos:pos+n]:chk^=q
  pos+=n
 end=(pos//16+1)*16
 assert data[end-1]==chk
 appended=data[23];assert appended in (0,1)
 if appended:
  assert H(data[:end])==data[end:end+32].hex()
 assert len(data)==end+32*appended
 return dict(segments=parts,chip=chip,img_hash_included=bool(appended),sha=H(data),bytes=len(data),header_spi=mode)
z=zipfile.ZipFile('owner.zip');assert z.testzip() is None
manifest=json.loads(z.read('ESSENTIALS-MANIFEST.json'))
for r in manifest['included']:
 data=z.read(r['path']);assert len(data)==r['bytes'] and H(data)==r['sha256']
targets=json.loads(z.read('CYD-Roofed-Lab001/evidence/FINAL-DELIVERY-MANIFEST.json'))
assert targets['native_output']==[320,240] and targets['fresh_samples']==76800 and targets['status']=='DRAFT/HOLD'
records={}
for n in z.namelist():
 if n.endswith('/firmware.bin'):
  assert '/apps/' in n or '/retained-controls/' in n
  records[n]=image(z.read(n))
assert len(records)==15 and len({i['sha'] for i in records.values()})==15
assert {r['app_sha256'] for r in targets['targets']}=={r['sha'] for n,r in records.items() if '/apps/' in n}
controls=[e['sha'] for n,e in records.items() if '/retained-controls/' in n]
assert set(controls)=={'a02114f434c0633997f4d128970c7a819d7012ba57fdff1765c734e5fb373e56','81a6155bca928dd27bdad1b6d58dd1efcf69da56780d17e37082d927785e93b0'}
bad=bytearray(z.read(next(iter(records))));bad[40]^=1
try:image(bad)
except AssertionError:pass
else:raise AssertionError('tampered image accepted')
t=tarfile.open('raw.tar.xz'); a={}
for name in ('crystal','atlas','nightwood'):
 p=f'A/evidence/final-host/{name}/equality/'
 read=lambda k:list(csv.DictReader(io.TextIOWrapper(t.extractfile(p+k+'/frames.csv'))))
 old,new=read('reference'),read('candidate')
 common=set(old[0]).intersection(new[0]); fields=sorted(x for x in common if x.endswith('_hash') or x in ('samples','case','ticks','geometry','range','name','scene','pose','state'))
 assert len(old)==len(new) and len(fields)>4
 diffs={k:sum(x[k]!=y[k] for x,y in zip(old,new)) for k in fields}
 assert not any(diffs.values()),(name,diffs)
 a[name]={'cases':len(old),'fields':fields,'counts_of_differences':diffs}
result=dict(owner_members=len(manifest['included']),firmware=records,app_tamper_rejected=True,archive_exact_pairs=a,host_witness=json.load(open('independent.json')),device_touched=False)
open('validation.json','w').write(json.dumps(result,indent=2)+'\n');print(len(manifest['included']),len(records),{k:v['cases'] for k,v in a.items()})
