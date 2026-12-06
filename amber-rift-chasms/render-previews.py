from pathlib import Path
from struct import pack,unpack
from zlib import compress,crc32
def png(path,w,h,rows):
    def chunk(t,b): return pack('>I',len(b))+t+b+pack('>I',crc32(t+b)&0xffffffff)
    Path(path).write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',pack('>IIBBBBB',w,h,8,2,0,0,0))+chunk(b'IDAT',compress(b''.join(b'\0'+r for r in rows),9))+chunk(b'IEND',b''))
files=['north-stock.raw','north-branch.raw','south-stock.raw','south-branch.raw']
images=[]
for f in files:
    pix=unpack('<76800H',Path(f).read_bytes())
    images.append(bytes(a for p in pix for a in ((p>>11)*255//31,((p>>5)&63)*255//63,(p&31)*255//31)))
png('turn-comparison.png',644,484,[images[0][y*960:y*960+960]+bytes(12)+images[1][y*960:y*960+960] for y in range(240)]+[bytes(644*3)]*4+
    [images[2][y*960:y*960+960]+bytes(12)+images[3][y*960:y*960+960] for y in range(240)])
h=Path('canonical-height.raw').read_bytes()
rows=[]
for y in range(128):
    row=b''.join(bytes((35,58,85) if v<62 else (225,167,90) if v<80 else (v*9//10,v*5//9,v//3))*4 for v in h[y*128:(y+1)*128])
    rows.extend([row]*4)
png('layout.png',512,512,rows)

