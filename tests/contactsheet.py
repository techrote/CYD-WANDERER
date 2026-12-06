import pathlib, struct, zlib
def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind+data))
images = []
for p in sorted(pathlib.Path(".").glob("crystal-*.ppm")):
    magic, size, maxval, rgb = p.read_bytes().split(b"\n",3)
    assert (magic, size, maxval, len(rgb)) == (b"P6", b"320 240", b"255", 320*240*3)
    images.append(rgb)
assert len(images) == 4
rows = [b"\0" + images[(y//240)*2][(y%240)*960:(y%240+1)*960]+images[(y//240)*2+1][(y%240)*960:(y%240+1)*960] for y in range(480)]
png = b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",640,480,8,2,0,0,0))+chunk(b"IDAT",zlib.compress(b"".join(rows),9))+chunk(b"IEND",b"")
pathlib.Path("crystal-preview.png").write_bytes(png)

